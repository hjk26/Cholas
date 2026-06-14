#ifndef AERO_PARSER_HPP
#define AERO_PARSER_HPP

#include "lexer.hpp"
#include <memory>
#include <string>
#include <vector>

// Core AST Base Node Type
enum class ASTNodeKind {
    PROGRAM,
    OBJECT_DECL,
    ACTION_DECL,
    VAR_ASSIGN,
    IF_STATEMENT,
    WHILE_STATEMENT,
    IDENTIFIER,
    LITERAL_NUMBER,
    LITERAL_STRING,
    BINARY_EXPR,
    METHOD_CALL
};

struct ASTNode {
    ASTNodeKind kind;
    virtual ~ASTNode() = default;
    explicit ASTNode(ASTNodeKind k) : kind(k) {}
};

struct ExpressionNode : public ASTNode {
    explicit ExpressionNode(ASTNodeKind k) : ASTNode(k) {}
};

struct IdentifierNode : public ExpressionNode {
    std::string name;
    explicit IdentifierNode(std::string n) : ExpressionNode(ASTNodeKind::IDENTIFIER), name(std::move(n)) {}
};

struct NumberNode : public ExpressionNode {
    std::string value;
    explicit NumberNode(std::string v) : ExpressionNode(ASTNodeKind::LITERAL_NUMBER), value(std::move(v)) {}
};

struct StringNode : public ExpressionNode {
    std::string value;
    explicit StringNode(std::string v) : ExpressionNode(ASTNodeKind::LITERAL_STRING), value(std::move(v)) {}
};

struct BinaryExpressionNode : public ExpressionNode {
    std::string op;
    std::shared_ptr<ExpressionNode> left;
    std::shared_ptr<ExpressionNode> right;
    BinaryExpressionNode(std::string o, std::shared_ptr<ExpressionNode> l, std::shared_ptr<ExpressionNode> r)
        : ExpressionNode(ASTNodeKind::BINARY_EXPR), op(std::move(o)), left(std::move(l)), right(std::move(r)) {}
};

struct MethodCallNode : public ExpressionNode {
    std::string object_scope; 
    std::string action_name;
    std::vector<std::shared_ptr<ExpressionNode>> arguments;
    MethodCallNode(std::string obj, std::string act, std::vector<std::shared_ptr<ExpressionNode>> args)
        : ExpressionNode(ASTNodeKind::METHOD_CALL), object_scope(std::move(obj)), action_name(std::move(act)), arguments(std::move(args)) {}
};

struct VariableAssignmentNode : public ASTNode {
    std::string target_name;
    std::string modifier; 
    std::shared_ptr<ExpressionNode> value;
    VariableAssignmentNode(std::string name, std::string mod, std::shared_ptr<ExpressionNode> val)
        : ASTNode(ASTNodeKind::VAR_ASSIGN), target_name(std::move(name)), modifier(std::move(mod)), value(std::move(val)) {}
};

struct ActionDeclarationNode : public ASTNode {
    std::string name;
    std::vector<std::string> parameters;
    std::vector<std::shared_ptr<ASTNode>> body;
    ActionDeclarationNode(std::string n, std::vector<std::string> params, std::vector<std::shared_ptr<ASTNode>> b)
        : ASTNode(ASTNodeKind::ACTION_DECL), name(std::move(n)), parameters(std::move(params)), body(std::move(b)) {}
};

struct ObjectDeclarationNode : public ASTNode {
    std::string name;
    std::vector<std::shared_ptr<ASTNode>> members; 
    ObjectDeclarationNode(std::string n, std::vector<std::shared_ptr<ASTNode>> mems)
        : ASTNode(ASTNodeKind::OBJECT_DECL), name(std::move(n)), members(std::move(mems)) {}
};

struct IfStatementNode : public ASTNode {
    std::shared_ptr<ExpressionNode> condition;
    std::vector<std::shared_ptr<ASTNode>> then_branch;
    std::vector<std::shared_ptr<ASTNode>> else_branch;
    IfStatementNode() : ASTNode(ASTNodeKind::IF_STATEMENT) {}
};

struct WhileStatementNode : public ASTNode {
    std::shared_ptr<ExpressionNode> condition;
    std::vector<std::shared_ptr<ASTNode>> body;
    WhileStatementNode() : ASTNode(ASTNodeKind::WHILE_STATEMENT) {}
};

struct ProgramNode : public ASTNode {
    std::vector<std::shared_ptr<ASTNode>> statements;
    explicit ProgramNode(std::vector<std::shared_ptr<ASTNode>> stmts)
        : ASTNode(ASTNodeKind::PROGRAM), statements(std::move(stmts)) {}
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    std::shared_ptr<ProgramNode> parse();

private:
    std::vector<Token> tokens;
    size_t pos = 0;

    Token peek() const;
    Token consume();
    Token expect(TokenKind kind, const std::string& error_message);
    
    std::shared_ptr<ASTNode> parse_statement();
    std::shared_ptr<ASTNode> parse_if_statement();
    std::shared_ptr<ASTNode> parse_while_statement();
    std::shared_ptr<ASTNode> parse_object_declaration();
    std::shared_ptr<ASTNode> parse_action_declaration();
    std::shared_ptr<ASTNode> parse_assignment_or_expression();
    std::shared_ptr<ExpressionNode> parse_expression();
    std::shared_ptr<ExpressionNode> parse_primary_expression();
};

#endif // AERO_PARSER_HPP