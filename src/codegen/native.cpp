#include "native.hpp"
#include <iostream>

void NativeCodeGen::write_indent() {
    for (int i = 0; i < indent_level; ++i) {
        ss << "    ";
    }
}

std::string NativeCodeGen::generate(const std::shared_ptr<ProgramNode>& root) {
    ss.str("");
    ss.clear();
    
    // Inject runtime dependencies and built-in type abstractions
    ss << get_stdlib_bootstrap() << "\n";
    
    visit_program(root);
    
    return ss.str();
}

void NativeCodeGen::visit(const std::shared_ptr<ASTNode>& node) {
    if (!node) return;
    
    switch (node->kind) {
        case ASTNodeKind::PROGRAM:
            visit_program(std::static_pointer_cast<ProgramNode>(node));
            break;
        case ASTNodeKind::OBJECT_DECL:
            visit_object_decl(std::static_pointer_cast<ObjectDeclarationNode>(node));
            break;
        case ASTNodeKind::ACTION_DECL:
            visit_action_decl(std::static_pointer_cast<ActionDeclarationNode>(node));
            break;
        case ASTNodeKind::VAR_ASSIGN:
            visit_var_assign(std::static_pointer_cast<VariableAssignmentNode>(node));
            break;
        // Add these two cases:
        case ASTNodeKind::IF_STATEMENT:
            visit_if_statement(std::static_pointer_cast<IfStatementNode>(node));
            break;
        case ASTNodeKind::WHILE_STATEMENT:
            visit_while_statement(std::static_pointer_cast<WhileStatementNode>(node));
            break;
        case ASTNodeKind::IDENTIFIER:
        case ASTNodeKind::LITERAL_NUMBER:
        case ASTNodeKind::LITERAL_STRING:
        case ASTNodeKind::BINARY_EXPR:
        case ASTNodeKind::METHOD_CALL:
            write_indent();
            visit_expression(std::static_pointer_cast<ExpressionNode>(node));
            ss << ";\n";
            break;
    }
}

void NativeCodeGen::visit_program(const std::shared_ptr<ProgramNode>& node) {
    // Generate declarations first to accommodate flexible sequencing rules
    for (const auto& stmt : node->statements) {
        if (stmt->kind == ASTNodeKind::OBJECT_DECL) {
            auto obj = std::static_pointer_cast<ObjectDeclarationNode>(stmt);
            ss << "struct " << obj->name << ";\n";
        }
    }
    ss << "\n";

    // Generate full structural code bodies
    for (const auto& stmt : node->statements) {
        visit(stmt);
    }
    
    // Native standalone application entry hook setup
    ss << "\nint main() {\n";
    ss << "    // Bootstrapping the main execution context loop\n";
    ss << "    if constexpr (requires { setup(); }) { setup(); }\n";
    ss << "    return 0;\n";
    ss << "}\n";
}

void NativeCodeGen::visit_object_decl(const std::shared_ptr<ObjectDeclarationNode>& node) {
    write_indent();
    ss << "struct " << node->name << " {\n";
    indent_level++;
    
    // Generate object property fields and actions
    for (const auto& member : node->members) {
        if (member->kind == ASTNodeKind::VAR_ASSIGN) {
            auto var = std::static_pointer_cast<VariableAssignmentNode>(member);
            write_indent();
            ss << "auto " << var->target_name << " = ";
            visit_expression(var->value);
            ss << ";\n";
        } else if (member->kind == ASTNodeKind::ACTION_DECL) {
            visit_action_decl(std::static_pointer_cast<ActionDeclarationNode>(member));
        }
    }
    
    indent_level--;
    write_indent();
    ss << "};\n\n";
}

void NativeCodeGen::visit_action_decl(const std::shared_ptr<ActionDeclarationNode>& node) {
    write_indent();
    
    // In C++20, using auto in parameter lists automatically creates optimized template functions
    ss << "auto " << node->name << "(";
    for (size_t i = 0; i < node->parameters.size(); ++i) {
        ss << "auto " << node->parameters[i];
        if (i + 1 < node->parameters.size()) ss << ", ";
    }
    ss << ") {\n";
    indent_level++;
    
    for (const auto& stmt : node->body) {
        visit(stmt);
    }
    
    indent_level--;
    write_indent();
    ss << "}\n";
}

void NativeCodeGen::visit_var_assign(const std::shared_ptr<VariableAssignmentNode>& node) {
    write_indent();
    std::string target = node->target_name;
    
    // Translate layman 'self.field' referencing to standard C++ pointer mappings
    if (target.rfind("self.", 0) == 0) {
        target = "this->" + target.substr(5);
    } else {
        // Automatically inject local variable instantiation flag if not scoped explicitly
        ss << "auto ";
    }
    
    ss << target << " " << node->modifier << " ";
    visit_expression(node->value);
    ss << ";\n";
}

void NativeCodeGen::visit_expression(const std::shared_ptr<ExpressionNode>& node) {
    if (!node) return;
    
    switch (node->kind) {
        case ASTNodeKind::IDENTIFIER: {
            auto id = std::static_pointer_cast<IdentifierNode>(node);
            std::string name = id->name;
            if (name.rfind("self.", 0) == 0) {
                name = "this->" + name.substr(5);
            }
            ss << name;
            break;
        }
        case ASTNodeKind::LITERAL_NUMBER: {
            auto num = std::static_pointer_cast<NumberNode>(node);
            ss << num->value;
            break;
        }
        case ASTNodeKind::LITERAL_STRING: {
            auto str = std::static_pointer_cast<StringNode>(node);
            ss << "std::string(\"" << str->value << "\")";
            break;
        }
        case ASTNodeKind::BINARY_EXPR: {
            auto bin = std::static_pointer_cast<BinaryExpressionNode>(node);
            ss << "(";
            visit_expression(bin->left);
            ss << " " << bin->op << " ";
            visit_expression(bin->right);
            ss << ")";
            break;
        }
        case ASTNodeKind::METHOD_CALL: {
            auto call = std::static_pointer_cast<MethodCallNode>(node);
            if (!call->object_scope.empty()) {
                std::string scope = call->object_scope;
                if (scope == "self") {
                    // 'this' is a pointer in C++, so it requires the arrow operator
                    ss << "this->" << call->action_name << "(";
                } else {
                    // Global and local object instances use standard dot notation
                    ss << scope << "." << call->action_name << "(";
                }
            } else {
                ss << call->action_name << "(";
            }
            
            for (size_t i = 0; i < call->arguments.size(); ++i) {
                visit_expression(call->arguments[i]);
                if (i + 1 < call->arguments.size()) ss << ", ";
            }
            ss << ")";
            break;
        }
        default:
            break;
    }
}

void NativeCodeGen::visit_if_statement(const std::shared_ptr<IfStatementNode>& node) {
    write_indent();
    ss << "if (";
    visit_expression(node->condition);
    ss << ") {\n";
    
    indent_level++;
    for (const auto& stmt : node->then_branch) {
        visit(stmt);
    }
    indent_level--;
    
    write_indent();
    ss << "}";
    
    if (!node->else_branch.empty()) {
        ss << " else {\n";
        indent_level++;
        for (const auto& stmt : node->else_branch) {
            visit(stmt);
        }
        indent_level--;
        write_indent();
        ss << "}\n";
    } else {
        ss << "\n";
    }
}

void NativeCodeGen::visit_while_statement(const std::shared_ptr<WhileStatementNode>& node) {
    write_indent();
    ss << "while (";
    visit_expression(node->condition);
    ss << ") {\n";
    
    indent_level++;
    for (const auto& stmt : node->body) {
        visit(stmt);
    }
    indent_level--;
    
    write_indent();
    ss << "}\n";
}

std::string NativeCodeGen::get_stdlib_bootstrap() {
    return R"aero_bootstrap(#include <iostream>
#include <string>
#include <vector>
#include <cmath>

// Core 3D Data Vectors Optimization
struct Vector {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vector() = default;
    Vector(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
    
    Vector operator+(const Vector& o) const { return Vector(x+o.x, y+o.y, z+o.z); }
    Vector operator*(float scalar) const { return Vector(x*scalar, y*scalar, z*scalar); }
    Vector& operator+=(const Vector& o) { x+=o.x; y+=o.y; z+=o.z; return *this; }
};

// Inline Print Abstraction
inline void print(const std::string& msg) {
    std::cout << msg << std::endl;
}
inline void print(double val) {
    std::cout << val << std::endl;
}

// Native Structural Canvas Framework
struct CanvasEngine {
    void clear(const std::string& color) {
        std::cout << "[Aero System Viewport Frame Buffer Flushed: " << color << "]" << std::endl;
    }
} canvas;

// Structural Native UI Panel Infrastructure Component Nodes
struct UIEngine {
    void panel(int x, int y, int w, int h, const std::string& title) {
        std::cout << "  -> UI Window Container Grid Mounted [" << title << "] Position: (" << x << "," << y << ")" << std::endl;
    }
    void button(int x, int y, int w, int h, const std::string& label) {
        std::cout << "  -> UI Control Button Process Link Placed [" << label << "]" << std::endl;
    }
} ui;
)aero_bootstrap";
}