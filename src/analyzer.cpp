#include "analyzer.hpp"
#include <iostream>

void SemanticAnalyzer::push_scope() {
    scope_stack.push_back(SymbolScope());
}

void SemanticAnalyzer::pop_scope() {
    if (!scope_stack.empty()) scope_stack.pop_back();
}

bool SemanticAnalyzer::is_variable_declared(const std::string& name) {
    for (auto it = scope_stack.rbegin(); it != scope_stack.rend(); ++it) {
        if (it->variables.find(name) != it->variables.end()) return true;
    }
    return false;
}

void SemanticAnalyzer::declare_variable(const std::string& name) {
    if (!scope_stack.empty()) {
        scope_stack.back().variables.insert(name);
    }
}

bool SemanticAnalyzer::analyze(const std::shared_ptr<ProgramNode>& root) {
    scope_stack.clear();
    object_registry.clear();
    push_scope(); // Global scope
    
    // Register global built-ins
    declare_variable("canvas");
    declare_variable("ui");
    
    bool status = visit_program(root);
    pop_scope();
    return status;
}

bool SemanticAnalyzer::visit(const std::shared_ptr<ASTNode>& node) {
    if (!node) return true;
    switch (node->kind) {
        case ASTNodeKind::PROGRAM:
            return visit_program(std::static_pointer_cast<ProgramNode>(node));
        case ASTNodeKind::OBJECT_DECL:
            return visit_object_decl(std::static_pointer_cast<ObjectDeclarationNode>(node));
        case ASTNodeKind::ACTION_DECL:
            return visit_action_decl(std::static_pointer_cast<ActionDeclarationNode>(node));
        case ASTNodeKind::VAR_ASSIGN:
            return visit_var_assign(std::static_pointer_cast<VariableAssignmentNode>(node));
        case ASTNodeKind::IF_STATEMENT: {
            auto if_node = std::static_pointer_cast<IfStatementNode>(node);
            if (!visit_expression(if_node->condition)) return false;
            push_scope();
            for (const auto& stmt : if_node->then_branch) if (!visit(stmt)) return false;
            pop_scope();
            push_scope();
            for (const auto& stmt : if_node->else_branch) if (!visit(stmt)) return false;
            pop_scope();
            return true;
        }
        case ASTNodeKind::WHILE_STATEMENT: {
            auto while_node = std::static_pointer_cast<WhileStatementNode>(node);
            if (!visit_expression(while_node->condition)) return false;
            push_scope();
            for (const auto& stmt : while_node->body) if (!visit(stmt)) return false;
            pop_scope();
            return true;
        }
        case ASTNodeKind::IDENTIFIER:
        case ASTNodeKind::LITERAL_NUMBER:
        case ASTNodeKind::LITERAL_STRING:
        case ASTNodeKind::BINARY_EXPR:
        case ASTNodeKind::METHOD_CALL:
            return visit_expression(std::static_pointer_cast<ExpressionNode>(node));
    }
    return false;
}

bool SemanticAnalyzer::visit_program(const std::shared_ptr<ProgramNode>& node) {
    // First pass: Discover object blueprints
    for (const auto& stmt : node->statements) {
        if (stmt->kind == ASTNodeKind::OBJECT_DECL) {
            auto obj = std::static_pointer_cast<ObjectDeclarationNode>(stmt);
            object_registry[obj->name] = std::unordered_set<std::string>();
        }
    }
    // Second pass: Deep semantic validation
    for (const auto& stmt : node->statements) {
        if (!visit(stmt)) return false;
    }
    return true;
}

bool SemanticAnalyzer::visit_object_decl(const std::shared_ptr<ObjectDeclarationNode>& node) {
    current_object_context = node->name;
    push_scope();
    
    // Auto-expose object context tracking reference
    declare_variable("self");
    
    for (const auto& member : node->members) {
        if (member->kind == ASTNodeKind::VAR_ASSIGN) {
            auto var = std::static_pointer_cast<VariableAssignmentNode>(member);
            object_registry[current_object_context].insert(var->target_name);
        }
        if (!visit(member)) return false;
    }
    
    pop_scope();
    current_object_context = "";
    return true;
}

bool SemanticAnalyzer::visit_action_decl(const std::shared_ptr<ActionDeclarationNode>& node) {
    push_scope();
    for (const auto& param : node->parameters) {
        declare_variable(param);
    }
    for (const auto& stmt : node->body) {
        if (!visit(stmt)) return false;
    }
    pop_scope();
    return true;
}

bool SemanticAnalyzer::visit_var_assign(const std::shared_ptr<VariableAssignmentNode>& node) {
    std::string target = node->target_name;
    if (target.rfind("self.", 0) == 0) {
        std::string field = target.substr(5);
        if (!current_object_context.empty()) {
            object_registry[current_object_context].insert(field);
        }
    } else {
        if (!is_variable_declared(target)) {
            declare_variable(target);
        }
    }
    return visit_expression(node->value);
}

bool SemanticAnalyzer::visit_expression(const std::shared_ptr<ExpressionNode>& node) {
    if (!node) return true;
    if (node->kind == ASTNodeKind::IDENTIFIER) {
        auto id = std::static_pointer_cast<IdentifierNode>(node);
        std::string name = id->name;
        if (name.rfind("self.", 0) != 0 && name.find('.') == std::string::npos) {
            if (!is_variable_declared(name)) {
                std::cerr << "Aero Semantic Error: Variable symbol '" << name << "' must be initialized before use.\n";
                return false;
            }
        }
    } else if (node->kind == ASTNodeKind::BINARY_EXPR) {
        auto bin = std::static_pointer_cast<BinaryExpressionNode>(node);
        return visit_expression(bin->left) && visit_expression(bin->right);
    } else if (node->kind == ASTNodeKind::METHOD_CALL) {
        auto call = std::static_pointer_cast<MethodCallNode>(node);
        for (const auto& arg : call->arguments) {
            if (!visit_expression(arg)) return false;
        }
    }
    return true;
}

bool SemanticAnalyzer::visit_if_statement(const std::shared_ptr<IfStatementNode>& node) {
    if (!visit_expression(node->condition)) return false;
    
    push_scope();
    for (const auto& stmt : node->then_branch) {
        if (!visit(stmt)) return false;
    }
    pop_scope();
    
    push_scope();
    for (const auto& stmt : node->else_branch) {
        if (!visit(stmt)) return false;
    }
    pop_scope();
    
    return true;
}

bool SemanticAnalyzer::visit_while_statement(const std::shared_ptr<WhileStatementNode>& node) {
    if (!visit_expression(node->condition)) return false;
    
    push_scope();
    for (const auto& stmt : node->body) {
        if (!visit(stmt)) return false;
    }
    pop_scope();
    
    return true;
}