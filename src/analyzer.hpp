#ifndef CHOLA_ANALYZER_HPP
#define CHOLA_ANALYZER_HPP

#include "parser.hpp"
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <vector>

struct SymbolScope {
    std::unordered_set<std::string> variables;
    std::unordered_set<std::string> actions;
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer() = default;
    bool analyze(const std::shared_ptr<ProgramNode>& root);

private:
    std::vector<SymbolScope> scope_stack;
    std::unordered_map<std::string, std::unordered_set<std::string>> object_registry;
    std::string current_object_context = "";

    void push_scope();
    void pop_scope();
    bool is_variable_declared(const std::string& name);
    void declare_variable(const std::string& name);

    bool visit(const std::shared_ptr<ASTNode>& node);
    bool visit_program(const std::shared_ptr<ProgramNode>& node);
    bool visit_object_decl(const std::shared_ptr<ObjectDeclarationNode>& node);
    bool visit_action_decl(const std::shared_ptr<ActionDeclarationNode>& node);
    bool visit_var_assign(const std::shared_ptr<VariableAssignmentNode>& node);
    bool visit_expression(const std::shared_ptr<ExpressionNode>& node);
    bool visit_if_statement(const std::shared_ptr<IfStatementNode>& node);
    bool visit_while_statement(const std::shared_ptr<WhileStatementNode>& node);
};

#endif // CHOLA_ANALYZER_HPP