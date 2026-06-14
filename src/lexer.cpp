#include "lexer.hpp"
#include <iostream>
#include <cctype>
#include <unordered_map>

Lexer::Lexer(std::string source) : src(std::move(source)) {}

char Lexer::peek() const {
    if (cursor >= src.length()) return '\0';
    return src[cursor];
}

char Lexer::consume() {
    if (cursor >= src.length()) return '\0';
    char current = src[cursor++];
    if (current == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }
    return current;
}

void Lexer::skip_whitespace_and_comments() {
    while (cursor < src.length()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r') {
            consume();
        } else if (c == '#') {
            // Comments run until the end of the line
            while (cursor < src.length() && peek() != '\n') {
                consume();
            }
        } else {
            break;
        }
    }
}

Token Lexer::read_identifier_or_keyword() {
    size_t start_col = column;
    std::string value;
    
    while (cursor < src.length() && (std::isalnum(peek()) || peek() == '_')) {
        value += consume();
    }

    // Explicit Layman Keyword Map
    static const std::unordered_map<std::string, TokenKind> keyword_map = {
        {"object",   TokenKind::OBJECT},
        {"action",   TokenKind::ACTION},
        {"project",  TokenKind::PROJECT},
        {"shared",   TokenKind::SHARED},
        {"hidden",   TokenKind::HIDDEN},
        {"auto",     TokenKind::AUTO},
        {"if",       TokenKind::IF},
        {"elif",     TokenKind::ELIF},
        {"else",     TokenKind::ELSE},
        {"loop",     TokenKind::LOOP},
        {"in",       TokenKind::IN},
        {"from",     TokenKind::FROM},
        {"to",       TokenKind::TO},
        {"step",     TokenKind::STEP},
        {"return",   TokenKind::RETURN},
        {"break",    TokenKind::BREAK},
        {"continue", TokenKind::CONTINUE},
        {"parallel", TokenKind::PARALLEL},
        {"thread",   TokenKind::THREAD},
        {"async",    TokenKind::ASYNC},
        {"await",    TokenKind::AWAIT},
        {"lock",     TokenKind::LOCK},
        {"try",      TokenKind::TRY},
        {"catch",    TokenKind::CATCH},
        {"use",      TokenKind::USE},
        {"as",       TokenKind::AS},
        {"true",     TokenKind::TRUE_VAL},
        {"false",    TokenKind::FALSE_VAL},
        {"null",     TokenKind::NULL_VAL}
    };

    auto it = keyword_map.find(value);
    if (it != keyword_map.end()) {
        return Token(it->second, value, line, start_col);
    }
    
    return Token(TokenKind::IDENTIFIER, value, line, start_col);
}

Token Lexer::read_numeric_literal() {
    size_t start_col = column;
    std::string value;
    bool has_dot = false;

    while (cursor < src.length()) {
        char c = peek();
        if (std::isdigit(c)) {
            value += consume();
        } else if (c == '.' && !has_dot) {
            // Ensure the next character is a digit so we don't consume a method dot
            if (cursor + 1 < src.length() && std::isdigit(src[cursor + 1])) {
                has_dot = true;
                value += consume();
            } else {
                break;
            }
        } else {
            break;
        }
    }
    return Token(TokenKind::NUMBER, value, line, start_col);
}

Token Lexer::read_string_literal() {
    size_t start_col = column;
    std::string value;
    consume(); // Absorb opening quote

    while (cursor < src.length() && peek() != '"') {
        if (peek() == '\n') {
            std::cerr << "Aero Lexer Error: Unclosed string literal at line " << line << "\n";
            exit(1);
        }
        value += consume();
    }
    consume(); // Absorb closing quote
    return Token(TokenKind::STRING, value, line, start_col);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    bool is_start_of_line = true;

    while (cursor < src.length()) {
        if (is_start_of_line) {
            size_t current_indent = 0;
            while (cursor < src.length() && (peek() == ' ' || peek() == '\t')) {
                char c = consume();
                current_indent += (c == '\t') ? 4 : 1; 
            }

            // Skip empty lines or lone comment lines completely
            if (peek() == '\n' || peek() == '#') {
                skip_whitespace_and_comments();
                if (peek() == '\n') consume();
                continue;
            }

            size_t previous_indent = indent_stack.back();
            if (current_indent > previous_indent) {
                indent_stack.push_back(current_indent);
                tokens.emplace_back(TokenKind::INDENT, "", line, current_indent);
            } else if (current_indent < previous_indent) {
                while (!indent_stack.empty() && indent_stack.back() > current_indent) {
                    indent_stack.pop_back();
                    tokens.emplace_back(TokenKind::DEDENT, "", line, current_indent);
                }
                if (indent_stack.back() != current_indent) {
                    std::cerr << "Aero Alignment Error: Inconsistent indentation step at line " << line << "\n";
                    exit(1);
                }
            }
            is_start_of_line = false;
        }

        skip_whitespace_and_comments();
        if (cursor >= src.length()) break;

        char c = peek();
        size_t current_col = column;

        if (c == '\n') {
            consume();
            tokens.emplace_back(TokenKind::NEWLINE, "\n", line - 1, current_col);
            is_start_of_line = true;
            continue;
        }

        if (std::isalpha(c) || c == '_') {
            tokens.push_back(read_identifier_or_keyword());
            continue;
        }

        if (std::isdigit(c)) {
            tokens.push_back(read_numeric_literal());
            continue;
        }

        if (c == '"') {
            tokens.push_back(read_string_literal());
            continue;
        }

        // Compound and Standard Symbol Detection
        consume();
        if (c == '=') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::EQUAL_TO, "==", line, current_col); }
            else { tokens.emplace_back(TokenKind::ASSIGN, "=", line, current_col); }
        } else if (c == '+') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::PLUS_ASSIGN, "+=", line, current_col); }
            else { tokens.emplace_back(TokenKind::PLUS, "+", line, current_col); }
        } else if (c == '-') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::MINUS_ASSIGN, "-=", line, current_col); }
            else { tokens.emplace_back(TokenKind::MINUS, "-", line, current_col); }
        } else if (c == '*') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::MULT_ASSIGN, "*=", line, current_col); }
            else { tokens.emplace_back(TokenKind::MULTIPLY, "*", line, current_col); }
        } else if (c == '/') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::DIV_ASSIGN, "/=", line, current_col); }
            else { tokens.emplace_back(TokenKind::DIVIDE, "/", line, current_col); }
        } else if (c == '!') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::NOT_EQUAL, "!=", line, current_col); }
            else { std::cerr << "Aero Lexer Error: Stray unexpected character '!' at line " << line << "\n"; exit(1); }
        } else if (c == '<') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::LESS_EQUAL, "<=", line, current_col); }
            else { tokens.emplace_back(TokenKind::LESS_THAN, "<", line, current_col); }
        } else if (c == '>') {
            if (peek() == '=') { consume(); tokens.emplace_back(TokenKind::GREATER_EQUAL, ">=", line, current_col); }
            else { tokens.emplace_back(TokenKind::GREATER_THAN, ">", line, current_col); }
        } else if (c == '(') { tokens.emplace_back(TokenKind::L_PAREN, "(", line, current_col); }
        else if (c == ')') { tokens.emplace_back(TokenKind::R_PAREN, ")", line, current_col); }
        else if (c == ':') { tokens.emplace_back(TokenKind::COLON, ":", line, current_col); }
        else if (c == ',') { tokens.emplace_back(TokenKind::COMMA, ",", line, current_col); }
        else if (c == '.') { tokens.emplace_back(TokenKind::DOT, ".", line, current_col); }
        else {
            std::cerr << "Aero Lexer Error: Unknown sequence target '" << c << "' found at line " << line << "\n";
            exit(1);
        }
    }

    // Clean up any remaining scopes out to column zero
    while (indent_stack.size() > 1) {
        indent_stack.pop_back();
        tokens.emplace_back(TokenKind::DEDENT, "", line, column);
    }
    tokens.emplace_back(TokenKind::END_OF_FILE, "", line, column);
    return tokens;
}