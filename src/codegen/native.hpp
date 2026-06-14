#ifndef AERO_NATIVE_HPP
#define AERO_NATIVE_HPP

#include "../parser.hpp"
#include <string>
#include <sstream>

class NativeCodeGen {
public:
    std::string generate(const std::shared_ptr<ProgramNode>& root);

private:
    std::stringstream ss;
    int indent_level = 0;

    void write_indent();
    void visit(const std::shared_ptr<ASTNode>& node);
    void visit_program(const std::shared_ptr<ProgramNode>& node);
    void visit_object_decl(const std::shared_ptr<ObjectDeclarationNode>& node);
    void visit_action_decl(const std::shared_ptr<ActionDeclarationNode>& node);
    void visit_var_assign(const std::shared_ptr<VariableAssignmentNode>& node);
    void visit_expression(const std::shared_ptr<ExpressionNode>& node);
    void visit_if_statement(const std::shared_ptr<IfStatementNode>& node);
    void visit_while_statement(const std::shared_ptr<WhileStatementNode>& node);
    
    std::string get_stdlib_bootstrap();
};

#endif // AERO_NATIVE_HPP