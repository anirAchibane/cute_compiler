#pragma once

#include <cstdint>
#include <string>

#include "ast.hpp"
#include "symbols.hpp"

class SemanticAnalyzer {
public:
    SymbolTable analyze(Program& program) const;

private:
    struct Analysis;

    void analyzeBlock(Block& block, Analysis& analysis) const;
    void analyzeStatement(Stmt& statement, Analysis& analysis) const;
    void analyzeConditionalBlock(Condition& condition, Block& body, Analysis& analysis) const;
    void analyzeExpression(Expr& expression, Analysis& analysis) const;
    std::int32_t validateLiteral(const std::string& digits, bool negative, SourceLocation location) const;
};
