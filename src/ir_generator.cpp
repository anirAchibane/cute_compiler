#include "ir_generator.hpp"

#include <stdexcept>

namespace {

ComparisonOp mapComparison(TokenType op) {
    switch (op) {
        case EQEQ: return ComparisonOp::Equal;
        case NOTEQ: return ComparisonOp::NotEqual;
        case LT: return ComparisonOp::Less;
        case LTEQ: return ComparisonOp::LessEqual;
        case GT: return ComparisonOp::Greater;
        case GTEQ: return ComparisonOp::GreaterEqual;
        default: throw std::logic_error("Invalid comparison operator in checked AST");
    }
}

LabelId resolvedLabel(std::optional<LabelId> id, const IRProgram& ir) {
    if (!id || *id >= ir.labelCount) {
        throw std::logic_error("IR generation requires a valid label ID");
    }
    return *id;
}

}  // namespace

IRProgram IRGenerator::generate(const Program& program, const SymbolTable& symbols) const {
    IRProgram ir;
    ir.variables = symbols.variables();
    ir.labelCount = symbols.labelCount();
    generateBlock(program.statements, ir);
    return ir;
}

void IRGenerator::generateBlock(const Block& block, IRProgram& ir) const {
    for (const auto& statement : block) {
        generateStatement(statement, ir);
    }
}

void IRGenerator::generateStatement(const Stmt& statement, IRProgram& ir) const {
    if (const auto* assignment = std::get_if<LetStmt>(&statement.node)) {
        const auto destination = variableRef(assignment->symbolId, ir);
        const auto value = generateExpression(*assignment->value, ir);
        ir.instructions.emplace_back(CopyInstruction{destination, value});
    } else if (const auto* print = std::get_if<PrintStmt>(&statement.node)) {
        const auto value = generateExpression(*print->value, ir);
        ir.instructions.emplace_back(PrintIntInstruction{value});
    } else if (const auto* text = std::get_if<PrintStringStmt>(&statement.node)) {
        const auto id = ir.strings.size();
        ir.strings.push_back(text->text);
        ir.instructions.emplace_back(PrintStringInstruction{id});
    } else if (const auto* input = std::get_if<InputStmt>(&statement.node)) {
        ir.instructions.emplace_back(ReadIntInstruction{variableRef(input->symbolId, ir)});
    } else if (const auto* conditional = std::get_if<IfStmt>(&statement.node)) {
        const auto end = ir.labelCount++;
        branchWhenFalse(conditional->condition, end, ir);
        generateBlock(conditional->body, ir);
        ir.instructions.emplace_back(LabelInstruction{end});
    } else if (const auto* loop = std::get_if<WhileStmt>(&statement.node)) {
        const auto test = ir.labelCount++;
        const auto end = ir.labelCount++;
        ir.instructions.emplace_back(LabelInstruction{test});
        branchWhenFalse(loop->condition, end, ir);
        generateBlock(loop->body, ir);
        ir.instructions.emplace_back(JumpInstruction{test});
        ir.instructions.emplace_back(LabelInstruction{end});
    } else if (const auto* label = std::get_if<LabelStmt>(&statement.node)) {
        ir.instructions.emplace_back(LabelInstruction{resolvedLabel(label->labelId, ir)});
    } else {
        const auto& jump = std::get<GotoStmt>(statement.node);
        ir.instructions.emplace_back(JumpInstruction{resolvedLabel(jump.labelId, ir)});
    }
}

void IRGenerator::branchWhenFalse(const Condition& condition, LabelId target, IRProgram& ir) const {
    const auto left = generateExpression(*condition.left, ir);
    const auto right = generateExpression(*condition.right, ir);
    ir.instructions.emplace_back(BranchFalseInstruction{mapComparison(condition.op), left, right, target});
}

Operand IRGenerator::generateExpression(const Expr& expression, IRProgram& ir) const {
    if (expression.literalValue) {
        return Immediate{*expression.literalValue};
    }
    if (const auto* variable = std::get_if<VariableExpr>(&expression.node)) {
        return variableRef(variable->symbolId, ir);
    }
    if (const auto* unary = std::get_if<UnaryExpr>(&expression.node)) {
        const auto operand = generateExpression(*unary->operand, ir);
        switch (unary->op) {
            case PLUS:
                return operand;
            case MINUS: {
                const auto result = newTemporary(ir);
                ir.instructions.emplace_back(ArithmeticInstruction{ArithmeticOp::Sub, result, Immediate{0}, operand});
                return result;
            }
            default:
                throw std::logic_error("Invalid unary operator in checked AST");
        }
    }
    if (const auto* binary = std::get_if<BinaryExpr>(&expression.node)) {
        const auto op = mapBinaryOperator(binary->op);
        const auto left = generateExpression(*binary->left, ir);
        const auto right = generateExpression(*binary->right, ir);
        const auto result = newTemporary(ir);
        ir.instructions.emplace_back(ArithmeticInstruction{op, result, left, right});
        return result;
    }

    throw std::logic_error("IR generation requires a validated integer literal");
}

TemporaryRef IRGenerator::newTemporary(IRProgram& ir) const {
    return TemporaryRef{ir.temporaryCount++};
}

ArithmeticOp IRGenerator::mapBinaryOperator(TokenType op) const {
    switch (op) {
        case PLUS:
            return ArithmeticOp::Add;
        case MINUS:
            return ArithmeticOp::Sub;
        case ASTERISK:
            return ArithmeticOp::Mul;
        case SLASH:
            return ArithmeticOp::Div;
        default:
            throw std::logic_error("Invalid binary operator in checked AST");
    }
}

VariableRef IRGenerator::variableRef(std::optional<SymbolId> id, const IRProgram& ir) const {
    if (!id || *id >= ir.variables.size()) {
        throw std::logic_error("IR generation requires a valid symbol ID");
    }
    return VariableRef{*id};
}
