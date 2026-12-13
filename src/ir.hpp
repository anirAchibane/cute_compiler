#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "symbols.hpp"

struct Immediate {
    std::int32_t value;
};

struct VariableRef {
    SymbolId id;
};

struct TemporaryRef {
    std::size_t id;
};

using Operand = std::variant<Immediate, VariableRef, TemporaryRef>;
using Destination = std::variant<VariableRef, TemporaryRef>;

enum class ArithmeticOp {
    Add,
    Sub,
    Mul,
    Div
};

inline std::string_view arithmeticMnemonic(ArithmeticOp op) {
    switch (op) {
        case ArithmeticOp::Add: return "add";
        case ArithmeticOp::Sub: return "sub";
        case ArithmeticOp::Mul: return "mul";
        case ArithmeticOp::Div: return "div";
    }
    throw std::logic_error("Unknown IR arithmetic operator");
}

struct CopyInstruction {
    Destination destination;
    Operand source;
};

struct ArithmeticInstruction {
    ArithmeticOp op;
    TemporaryRef destination;
    Operand left;
    Operand right;
};

struct PrintIntInstruction {
    Operand value;
};

struct ReadIntInstruction {
    VariableRef destination;
};

struct PrintStringInstruction {
    std::size_t stringId;
};

enum class ComparisonOp { Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual };

struct LabelInstruction {
    LabelId label;
};

struct JumpInstruction {
    LabelId target;
};

struct BranchFalseInstruction {
    ComparisonOp op;
    Operand left;
    Operand right;
    LabelId target;
};

using IRInstruction = std::variant<CopyInstruction, ArithmeticInstruction, PrintIntInstruction,
    ReadIntInstruction, PrintStringInstruction, LabelInstruction, JumpInstruction, BranchFalseInstruction>;

struct IRProgram {
    std::vector<IRInstruction> instructions;
    std::vector<VariableSymbol> variables;
    std::size_t temporaryCount = 0;
    std::vector<std::string> strings;
    std::size_t labelCount = 0;
};
