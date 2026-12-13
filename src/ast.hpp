#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "diagnostic.hpp"
#include "lexer.hpp"
#include "symbols.hpp"

struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct IntegerExpr {
    std::string digits;
};

struct VariableExpr {
    std::string name;
    std::optional<SymbolId> symbolId = std::nullopt;
};

struct UnaryExpr {
    TokenType op;
    ExprPtr operand;
};

struct BinaryExpr {
    TokenType op;
    ExprPtr left;
    ExprPtr right;
};

struct Expr {
    SourceLocation location;
    std::variant<IntegerExpr, VariableExpr, UnaryExpr, BinaryExpr> node;
    std::optional<std::int32_t> literalValue = std::nullopt;
};

struct LetStmt {
    std::string target;
    SourceLocation targetLocation;
    ExprPtr value;
    std::optional<SymbolId> symbolId = std::nullopt;
};

struct PrintStmt {
    ExprPtr value;
};

struct PrintStringStmt {
    std::string text;
};

struct InputStmt {
    std::string target;
    SourceLocation targetLocation;
    std::optional<SymbolId> symbolId = std::nullopt;
};

struct Condition {
    TokenType op;
    ExprPtr left;
    ExprPtr right;
};

struct Stmt;
using Block = std::vector<Stmt>;

struct IfStmt {
    Condition condition;
    Block body;
};

struct WhileStmt {
    Condition condition;
    Block body;
};

struct LabelStmt {
    std::string name;
    SourceLocation nameLocation;
    std::optional<LabelId> labelId = std::nullopt;
};

struct GotoStmt {
    std::string target;
    SourceLocation targetLocation;
    std::optional<LabelId> labelId = std::nullopt;
};

struct Stmt {
    SourceLocation location;
    std::variant<LetStmt, PrintStmt, PrintStringStmt, InputStmt, IfStmt, WhileStmt, LabelStmt, GotoStmt> node;
};

struct Program {
    Block statements;
};
