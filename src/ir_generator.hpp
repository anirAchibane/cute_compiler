#pragma once

#include <optional>

#include "ast.hpp"
#include "ir.hpp"

class IRGenerator {
public:
    IRProgram generate(const Program& program, const SymbolTable& symbols) const;

private:
    void generateBlock(const Block& block, IRProgram& ir) const;
    void generateStatement(const Stmt& statement, IRProgram& ir) const;
    void branchWhenFalse(const Condition& condition, LabelId target, IRProgram& ir) const;
    Operand generateExpression(const Expr& expression, IRProgram& ir) const;
    TemporaryRef newTemporary(IRProgram& ir) const;
    ArithmeticOp mapBinaryOperator(TokenType op) const;
    VariableRef variableRef(std::optional<SymbolId> id, const IRProgram& ir) const;
};
