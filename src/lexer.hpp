#ifndef AERO_LEXER_HPP
#define AERO_LEXER_HPP

#include <string>
#include <vector>
#include <ostream>

// Every single structural component type inside our Layman Aero syntax
enum class TokenKind {
    // Structural Metadata
    END_OF_FILE,
    NEWLINE,
    INDENT,
    DEDENT,

    // Core Layman Keywords (Data & Layout Structures)
    OBJECT,       // 'object'
    ACTION,       // 'action'
    PROJECT,      // 'project'
    SHARED,       // 'shared'
    HIDDEN,       // 'hidden'
    AUTO,         // 'auto'

    // Execution Flow & Control Keywords
    IF,           // 'if'
    ELIF,         // 'elif'
    ELSE,         // 'else'
    LOOP,         // 'loop'
    IN,           // 'in'
    FROM,         // 'from'
    TO,           // 'to'
    STEP,         // 'step'
    RETURN,       // 'return'
    BREAK,        // 'break'
    CONTINUE,     // 'continue'

    // Concurrency & Parallelism Keywords
    PARALLEL,     // 'parallel'
    THREAD,       // 'thread'
    ASYNC,        // 'async'
    AWAIT,        // 'await'
    LOCK,         // 'lock'

    // Error Handling Keywords
    TRY,          // 'try'
    CATCH,        // 'catch'

    // Module & Bridge Keywords
    USE,          // 'use'
    AS,           // 'as'

    // Primitive Literals & Identifiers
    IDENTIFIER,   // e.g., player, car_position, canvas_clear (Native functions pass here)
    NUMBER,       // e.g., 5, 12.5, -0.75
    STRING,       // e.g., "Hello Aero"
    TRUE_VAL,     // 'true'
    FALSE_VAL,    // 'false'
    NULL_VAL,     // 'null'

    // Operational Assignment Symbols
    ASSIGN,       // '='
    PLUS_ASSIGN,  // '+='
    MINUS_ASSIGN, // '-='
    MULT_ASSIGN,  // '*='
    DIV_ASSIGN,   // '/='

    // Mathematical Evaluation Symbols
    PLUS,         // '+'
    MINUS,        // '-'
    MULTIPLY,     // '*'
    DIVIDE,       // '/'
    
    // Logical Comparison Symbols
    EQUAL_TO,     // '== '
    NOT_EQUAL,    // '!='
    LESS_THAN,    // '<'
    GREATER_THAN, // '>'
    LESS_EQUAL,   // '<='
    GREATER_EQUAL,// '>='
    
    // Syntactical Delimiters
    L_PAREN,      // '('
    R_PAREN,      // ')'
    COLON,        // ':'
    COMMA,        // ','
    DOT           // '.' (Used for invoking methods or library hooks like object.position)
};

// Represents a clean token packet captured from raw source text
struct Token {
    TokenKind kind;
    std::string value;
    size_t line;
    size_t column;

    Token(TokenKind k, std::string v, size_t l, size_t c)
        : kind(k), value(std::move(v)), line(l), column(c) {}
};

class Lexer {
public:
    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

private:
    std::string src;
    size_t cursor = 0;
    size_t line = 1;
    size_t column = 1;

    // Tracker stack to monitor layout spaces and emit INDENT/DEDENT blocks smoothly
    std::vector<size_t> indent_stack = {0};
    std::vector<Token> pending_tokens;

    char peek() const;
    char consume();
    void skip_whitespace_and_comments();
    Token read_identifier_or_keyword();
    Token read_numeric_literal();
    Token read_string_literal();
    size_t calculate_leading_spaces();
};

#endif // AERO_LEXER_HPP