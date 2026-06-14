#include "parser.hpp"
#include <iostream>
#include <stdexcept>

Parser::Parser(std::vector<Token> tokens) : tokens(std::move(tokens)) {}

Token Parser::peek() const {
    if (pos >= tokens.size()) {
        return Token(TokenKind::END_OF_FILE, "", 0, 0);
    }
    return tokens[pos];
}

Token Parser::consume() {
    if (pos >= tokens.size()) {
        return Token(TokenKind::END_OF_FILE, "", 0, 0);
    }
    return tokens[pos++];
}

Token Parser::expect(TokenKind kind, const std::string& error_message) {
    Token t = peek();
    if (t.kind != kind) {
        std::cerr << "Aero Parser Error at line " << t.line << ", column " << t.column 
                  << ": " << error_message << " (Found '" << t.value << "')\n";
        exit(1);
    }
    return consume();
}

std::shared_ptr<ProgramNode> Parser::parse() {
    std::vector<std::shared_ptr<ASTNode>> statements;
    while (peek().kind != TokenKind::END_OF_FILE) {
        if (peek().kind == TokenKind::NEWLINE) {
            consume();
            continue;
        }
        auto stmt = parse_statement();
        if (stmt) {
            statements.push_back(stmt);
        }
    }
    return std::make_shared<ProgramNode>(statements);
}

std::shared_ptr<ASTNode> Parser::parse_statement() {
    Token t = peek();
    if (t.kind == TokenKind::OBJECT) {
        return parse_object_declaration();
    } else if (t.kind == TokenKind::ACTION) {
        return parse_action_declaration();
    } else if (t.kind == TokenKind::IF) {
        return parse_if_statement();
    } else if (t.kind == TokenKind::LOOP) {
        return parse_while_statement();
    } else {
        return parse_assignment_or_expression();
    }
}

std::shared_ptr<ASTNode> Parser::parse_if_statement() {
    consume(); // absorb 'if'
    auto node = std::make_shared<IfStatementNode>();
    node->condition = parse_expression();
    expect(TokenKind::COLON, "Expected ':' after if condition");
    expect(TokenKind::NEWLINE, "Expected newline after if statement");
    expect(TokenKind::INDENT, "Expected indented block for if body");

    while (peek().kind != TokenKind::DEDENT && peek().kind != TokenKind::END_OF_FILE) {
        if (peek().kind == TokenKind::NEWLINE) { consume(); continue; }
        if (auto stmt = parse_statement()) node->then_branch.push_back(stmt);
    }
    expect(TokenKind::DEDENT, "Expected dedent alignment at end of if block");

    if (peek().kind == TokenKind::ELSE) {
        consume(); // absorb 'else'
        expect(TokenKind::COLON, "Expected ':' after else");
        expect(TokenKind::NEWLINE, "Expected newline after else statement");
        expect(TokenKind::INDENT, "Expected indented block for else body");

        while (peek().kind != TokenKind::DEDENT && peek().kind != TokenKind::END_OF_FILE) {
            if (peek().kind == TokenKind::NEWLINE) { consume(); continue; }
            if (auto stmt = parse_statement()) node->else_branch.push_back(stmt);
        }
        expect(TokenKind::DEDENT, "Expected dedent alignment at end of else block");
    }
    return node;
}

std::shared_ptr<ASTNode> Parser::parse_while_statement() {
    consume(); // absorb 'loop'
    auto node = std::make_shared<WhileStatementNode>();
    node->condition = parse_expression();
    expect(TokenKind::COLON, "Expected ':' after loop condition");
    expect(TokenKind::NEWLINE, "Expected newline after loop statement");
    expect(TokenKind::INDENT, "Expected indented block for loop body");

    while (peek().kind != TokenKind::DEDENT && peek().kind != TokenKind::END_OF_FILE) {
        if (peek().kind == TokenKind::NEWLINE) { consume(); continue; }
        if (auto stmt = parse_statement()) node->body.push_back(stmt);
    }
    expect(TokenKind::DEDENT, "Expected dedent alignment at end of loop block");
    return node;
}

std::shared_ptr<ASTNode> Parser::parse_object_declaration() {
    consume(); // absorb 'object'
    Token name_tok = expect(TokenKind::IDENTIFIER, "Expected object name identifier");
    expect(TokenKind::COLON, "Expected ':' after object definition name");
    expect(TokenKind::NEWLINE, "Expected newline after object colon signature");
    expect(TokenKind::INDENT, "Expected indented layout block for object body contents");

    std::vector<std::shared_ptr<ASTNode>> members;
    while (peek().kind != TokenKind::DEDENT && peek().kind != TokenKind::END_OF_FILE) {
        if (peek().kind == TokenKind::NEWLINE) {
            consume();
            continue;
        }
        auto stmt = parse_statement();
        if (stmt) {
            members.push_back(stmt);
        }
    }
    expect(TokenKind::DEDENT, "Expected dedent alignment at end of object scope block");
    return std::make_shared<ObjectDeclarationNode>(name_tok.value, members);
}

std::shared_ptr<ASTNode> Parser::parse_action_declaration() {
    consume(); // absorb 'action'
    Token name_tok = expect(TokenKind::IDENTIFIER, "Expected action name identifier");
    expect(TokenKind::L_PAREN, "Expected '(' after action name");
    
    std::vector<std::string> parameters;
    if (peek().kind != TokenKind::R_PAREN) {
        Token param = expect(TokenKind::IDENTIFIER, "Expected parameter identification token");
        parameters.push_back(param.value);
        while (peek().kind == TokenKind::COMMA) {
            consume(); 
            Token next_param = expect(TokenKind::IDENTIFIER, "Expected parameter identification token after comma");
            parameters.push_back(next_param.value);
        }
    }
    expect(TokenKind::R_PAREN, "Expected ')' after action parameter definition fields");
    expect(TokenKind::COLON, "Expected ':' after action definition signature");
    expect(TokenKind::NEWLINE, "Expected newline after action definition colon");
    expect(TokenKind::INDENT, "Expected indented layout block for action routine operations body");

    std::vector<std::shared_ptr<ASTNode>> body;
    while (peek().kind != TokenKind::DEDENT && peek().kind != TokenKind::END_OF_FILE) {
        if (peek().kind == TokenKind::NEWLINE) {
            consume();
            continue;
        }
        auto stmt = parse_statement();
        if (stmt) {
            body.push_back(stmt);
        }
    }
    expect(TokenKind::DEDENT, "Expected dedent alignment at end of action body block layout scope");
    return std::make_shared<ActionDeclarationNode>(name_tok.value, parameters, body);
}

std::shared_ptr<ASTNode> Parser::parse_assignment_or_expression() {
    size_t lookahead = pos;
    bool is_assign = false;
    std::string target;
    std::string modifier;

    if (tokens[lookahead].kind == TokenKind::IDENTIFIER) {
        target = tokens[lookahead].value;
        lookahead++;
        
        // Handle self.target style object scope paths
        if (target == "self" && lookahead < tokens.size() && tokens[lookahead].kind == TokenKind::DOT) {
            lookahead++; 
            if (lookahead < tokens.size() && tokens[lookahead].kind == TokenKind::IDENTIFIER) {
                target = "self." + tokens[lookahead].value;
                lookahead++;
            }
        }

        if (lookahead < tokens.size()) {
            TokenKind k = tokens[lookahead].kind;
            if (k == TokenKind::ASSIGN || k == TokenKind::PLUS_ASSIGN || 
                k == TokenKind::MINUS_ASSIGN || k == TokenKind::MULT_ASSIGN || k == TokenKind::DIV_ASSIGN) {
                is_assign = true;
                modifier = tokens[lookahead].value;
            }
        }
    }

    if (is_assign) {
        while (pos < lookahead) {
            consume();
        }
        consume(); // absorb assignment operator
        auto val_expr = parse_expression();
        if (peek().kind == TokenKind::NEWLINE) consume();
        return std::make_shared<VariableAssignmentNode>(target, modifier, val_expr);
    }

    auto expr = parse_expression();
    if (peek().kind == TokenKind::NEWLINE) consume();
    return expr;
}

std::shared_ptr<ExpressionNode> Parser::parse_expression() {
    auto left = parse_primary_expression();

    TokenKind k = peek().kind;
    while (k == TokenKind::PLUS || k == TokenKind::MINUS || 
           k == TokenKind::MULTIPLY || k == TokenKind::DIVIDE ||
           k == TokenKind::EQUAL_TO || k == TokenKind::NOT_EQUAL ||
           k == TokenKind::LESS_THAN || k == TokenKind::GREATER_THAN ||
           k == TokenKind::LESS_EQUAL || k == TokenKind::GREATER_EQUAL) {
        
        Token op_tok = consume();
        auto right = parse_primary_expression();
        left = std::make_shared<BinaryExpressionNode>(op_tok.value, left, right);
        k = peek().kind;
    }
    return left;
}

std::shared_ptr<ExpressionNode> Parser::parse_primary_expression() {
    Token t = peek();
    if (t.kind == TokenKind::NUMBER) {
        consume();
        return std::make_shared<NumberNode>(t.value);
    } else if (t.kind == TokenKind::STRING) {
        consume();
        return std::make_shared<StringNode>(t.value);
    } else if (t.kind == TokenKind::IDENTIFIER) {
        consume();
        std::string name = t.value;

        // Manage field invocations or library hooks like object.position or ui.panel(x)
        if (peek().kind == TokenKind::DOT) {
            consume(); 
            Token method_tok = expect(TokenKind::IDENTIFIER, "Expected sub-property or action identifier after '.' selector");
            
            if (peek().kind == TokenKind::L_PAREN) {
                consume(); 
                std::vector<std::shared_ptr<ExpressionNode>> args;
                if (peek().kind != TokenKind::R_PAREN) {
                    args.push_back(parse_expression());
                    while (peek().kind == TokenKind::COMMA) {
                        consume(); 
                        args.push_back(parse_expression());
                    }
                }
                expect(TokenKind::R_PAREN, "Expected ')' concluding method call argument array tracking");
                return std::make_shared<MethodCallNode>(name, method_tok.value, args);
            } else {
                return std::make_shared<IdentifierNode>(name + "." + method_tok.value);
            }
        }
        
        if (peek().kind == TokenKind::L_PAREN) {
            consume(); 
            std::vector<std::shared_ptr<ExpressionNode>> args;
            if (peek().kind != TokenKind::R_PAREN) {
                args.push_back(parse_expression());
                while (peek().kind == TokenKind::COMMA) {
                    consume(); 
                    args.push_back(parse_expression());
                }
            }
            expect(TokenKind::R_PAREN, "Expected ')' concluding localized action call tracking");
            return std::make_shared<MethodCallNode>("", name, args);
        }

        return std::make_shared<IdentifierNode>(name);
    } else if (t.kind == TokenKind::L_PAREN) {
        consume(); 
        auto expr = parse_expression();
        expect(TokenKind::R_PAREN, "Expected matching closing bracket ')' for explicit expression encapsulation");
        return expr;
    }

    std::cerr << "Aero Parser Error at line " << t.line << ", column " << t.column 
              << ": Unexpected token pattern component inside expression context '" << t.value << "'\n";
    exit(1);
}