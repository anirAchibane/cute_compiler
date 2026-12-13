#include "dump.hpp"

#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace {

const char* binaryName(TokenType op) {
    switch (op) {
        case PLUS: return "Add";
        case MINUS: return "Subtract";
        case ASTERISK: return "Multiply";
        case SLASH: return "Divide";
        default: throw std::logic_error("Unknown AST binary operator");
    }
}

void dumpExpression(const Expr& expression, std::ostream& out) {
    if (const auto* integer = std::get_if<IntegerExpr>(&expression.node)) {
        out << "Integer(" << integer->digits << ')';
    } else if (const auto* variable = std::get_if<VariableExpr>(&expression.node)) {
        out << "Variable(" << variable->name << ')';
    } else if (const auto* unary = std::get_if<UnaryExpr>(&expression.node)) {
        out << (unary->op == MINUS ? "Negate(" : "Positive(");
        dumpExpression(*unary->operand, out);
        out << ')';
    } else {
        const auto& binary = std::get<BinaryExpr>(expression.node);
        out << binaryName(binary.op) << '(';
        dumpExpression(*binary.left, out);
        out << ", ";
        dumpExpression(*binary.right, out);
        out << ')';
    }
}

void dumpSlot(const Destination& slot, const IRProgram& ir, std::ostream& out) {
    if (const auto* variable = std::get_if<VariableRef>(&slot)) {
        out << ir.variables.at(variable->id).name;
    } else {
        out << "%t" << std::get<TemporaryRef>(slot).id;
    }
}

void dumpOperand(const Operand& operand, const IRProgram& ir, std::ostream& out) {
    if (const auto* immediate = std::get_if<Immediate>(&operand)) {
        out << immediate->value;
    } else if (const auto* variable = std::get_if<VariableRef>(&operand)) {
        dumpSlot(*variable, ir, out);
    } else {
        dumpSlot(std::get<TemporaryRef>(operand), ir, out);
    }
}

std::string_view comparisonText(ComparisonOp op) {
    switch (op) {
        case ComparisonOp::Equal: return "==";
        case ComparisonOp::NotEqual: return "!=";
        case ComparisonOp::Less: return "<";
        case ComparisonOp::LessEqual: return "<=";
        case ComparisonOp::Greater: return ">";
        case ComparisonOp::GreaterEqual: return ">=";
    }
    throw std::logic_error("Unknown IR comparison operator");
}

void dumpCondition(const Condition& condition, std::ostream& out) {
    out << tokenName(condition.op) << '(';
    dumpExpression(*condition.left, out);
    out << ", ";
    dumpExpression(*condition.right, out);
    out << ')';
}

void dumpBlock(const Block& block, std::ostream& out, std::size_t depth) {
    const std::string indent(depth * 2, ' ');
    for (const auto& statement : block) {
        out << indent;
        if (const auto* assignment = std::get_if<LetStmt>(&statement.node)) {
            out << "Let(" << assignment->target << ", ";
            dumpExpression(*assignment->value, out);
            out << ')';
        } else if (const auto* print = std::get_if<PrintStmt>(&statement.node)) {
            out << "Print(";
            dumpExpression(*print->value, out);
            out << ')';
        } else if (const auto* text = std::get_if<PrintStringStmt>(&statement.node)) {
            out << "Print(" << std::quoted(text->text) << ')';
        } else if (const auto* input = std::get_if<InputStmt>(&statement.node)) {
            out << "Input(" << input->target << ')';
        } else if (const auto* conditional = std::get_if<IfStmt>(&statement.node)) {
            out << "If(";
            dumpCondition(conditional->condition, out);
            out << ")\n";
            dumpBlock(conditional->body, out, depth + 1);
            out << indent << "EndIf";
        } else if (const auto* loop = std::get_if<WhileStmt>(&statement.node)) {
            out << "While(";
            dumpCondition(loop->condition, out);
            out << ")\n";
            dumpBlock(loop->body, out, depth + 1);
            out << indent << "EndWhile";
        } else if (const auto* label = std::get_if<LabelStmt>(&statement.node)) {
            out << "Label(" << label->name << ')';
        } else {
            out << "Goto(" << std::get<GotoStmt>(statement.node).target << ')';
        }
        out << '\n';
    }
}

}  // namespace

void dumpTokens(const std::vector<Token>& tokens, std::ostream& out) {
    for (const auto& token : tokens) {
        out << tokenName(token.get_type());
        if (!token.get_attribute().empty() || token.get_type() == STRING) {
            out << '(' << token.get_attribute() << ')';
        }
        out << '\n';
    }
}

void dumpAst(const Program& program, std::ostream& out) {
    dumpBlock(program.statements, out, 0);
}

void dumpIR(const IRProgram& ir, std::ostream& out) {
    for (const auto& instruction : ir.instructions) {
        if (const auto* copy = std::get_if<CopyInstruction>(&instruction)) {
            dumpSlot(copy->destination, ir, out);
            out << " = copy ";
            dumpOperand(copy->source, ir, out);
        } else if (const auto* arithmetic = std::get_if<ArithmeticInstruction>(&instruction)) {
            dumpSlot(arithmetic->destination, ir, out);
            out << " = " << arithmeticMnemonic(arithmetic->op) << ' ';
            dumpOperand(arithmetic->left, ir, out);
            out << ", ";
            dumpOperand(arithmetic->right, ir, out);
        } else if (const auto* print = std::get_if<PrintIntInstruction>(&instruction)) {
            out << "print_int ";
            dumpOperand(print->value, ir, out);
        } else if (const auto* read = std::get_if<ReadIntInstruction>(&instruction)) {
            dumpSlot(read->destination, ir, out);
            out << " = read_int";
        } else if (const auto* text = std::get_if<PrintStringInstruction>(&instruction)) {
            out << "print_string " << std::quoted(ir.strings.at(text->stringId));
        } else if (const auto* label = std::get_if<LabelInstruction>(&instruction)) {
            out << "%L" << label->label << ':';
        } else if (const auto* jump = std::get_if<JumpInstruction>(&instruction)) {
            out << "jump %L" << jump->target;
        } else {
            const auto& branch = std::get<BranchFalseInstruction>(instruction);
            out << "branch_false ";
            dumpOperand(branch.left, ir, out);
            out << ' ' << comparisonText(branch.op) << ' ';
            dumpOperand(branch.right, ir, out);
            out << ", %L" << branch.target;
        }
        out << '\n';
    }
}
