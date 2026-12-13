#include "riscv_emitter.hpp"

#include <sstream>

namespace {

std::string labelName(LabelId id) {
    return "block_" + std::to_string(id);
}

std::string stringLabel(std::size_t id) {
    return "str_" + std::to_string(id);
}

void emitJump(LabelId target, std::ostream& out) {
    out << "    la t2, " << labelName(target) << '\n'
        << "    jr t2\n";
}

void emitPrintNewline(std::ostream& out) {
    out << "    li a0, 10\n"
           "    li a7, 11\n"
           "    ecall\n";
}

struct TrueBranch {
    std::string_view mnemonic;
    bool swapOperands;
};

TrueBranch branchWhenTrue(ComparisonOp op) {
    switch (op) {
        case ComparisonOp::Equal: return {"beq", false};
        case ComparisonOp::NotEqual: return {"bne", false};
        case ComparisonOp::Less: return {"blt", false};
        case ComparisonOp::LessEqual: return {"bge", true};
        case ComparisonOp::Greater: return {"blt", true};
        case ComparisonOp::GreaterEqual: return {"bge", false};
    }
    throw std::logic_error("Unknown IR comparison operator");
}

}  // namespace

std::string RiscVEmitter::emit(const IRProgram& ir) const {
    std::ostringstream out;
    out.exceptions(std::ios::badbit | std::ios::failbit);
    emitDataSection(ir, out);
    out << "\n.text\n.globl main\nmain:\n";
    for (std::size_t index = 0; index < ir.instructions.size(); ++index) {
        emitInstruction(ir.instructions[index], index, out);
    }
    out << "    li a7, 10\n"
           "    ecall\n";
    return out.str();
}

void RiscVEmitter::emitDataSection(const IRProgram& ir, std::ostream& out) const {
    out << ".data\n.align 2\n";
    for (SymbolId id = 0; id < ir.variables.size(); ++id) {
        out << slotLabel(VariableRef{id}) << ": .word 0\n";
    }
    for (std::size_t id = 0; id < ir.temporaryCount; ++id) {
        out << slotLabel(TemporaryRef{id}) << ": .word 0\n";
    }
    for (std::size_t id = 0; id < ir.strings.size(); ++id) {
        const auto& text = ir.strings[id];
        out << stringLabel(id) << ":\n";
        // Emit literal bytes so punctuation and non-ASCII text never become assembler syntax.
        constexpr std::size_t bytesPerLine = 16;
        for (std::size_t offset = 0; offset < text.size(); ++offset) {
            out << (offset % bytesPerLine == 0 ? "    .byte " : ", ")
                << static_cast<unsigned int>(static_cast<unsigned char>(text[offset]));
            if ((offset + 1) % bytesPerLine == 0 || offset + 1 == text.size()) {
                out << '\n';
            }
        }
        out << "    .byte 0\n";
    }
}

void RiscVEmitter::emitInstruction(const IRInstruction& instruction, std::size_t index, std::ostream& out) const {
    if (const auto* copy = std::get_if<CopyInstruction>(&instruction)) {
        loadOperand(copy->source, "t0", out);
        storeResult(copy->destination, "t0", out);
    } else if (const auto* arithmetic = std::get_if<ArithmeticInstruction>(&instruction)) {
        loadOperand(arithmetic->left, "t0", out);
        loadOperand(arithmetic->right, "t1", out);
        out << "    " << arithmeticMnemonic(arithmetic->op) << " t0, t0, t1\n";
        storeResult(arithmetic->destination, "t0", out);
    } else if (const auto* print = std::get_if<PrintIntInstruction>(&instruction)) {
        loadOperand(print->value, "a0", out);
        out << "    li a7, 1\n"
               "    ecall\n";
        emitPrintNewline(out);
    } else if (const auto* read = std::get_if<ReadIntInstruction>(&instruction)) {
        out << "    li a7, 5\n"
               "    ecall\n";
        storeResult(read->destination, "a0", out);
    } else if (const auto* text = std::get_if<PrintStringInstruction>(&instruction)) {
        out << "    la a0, " << stringLabel(text->stringId) << '\n'
            << "    li a7, 4\n"
               "    ecall\n";
        emitPrintNewline(out);
    } else if (const auto* label = std::get_if<LabelInstruction>(&instruction)) {
        out << labelName(label->label) << ":\n";
    } else if (const auto* jump = std::get_if<JumpInstruction>(&instruction)) {
        emitJump(jump->target, out);
    } else {
        emitBranch(std::get<BranchFalseInstruction>(instruction), index, out);
    }
}

void RiscVEmitter::emitBranch(const BranchFalseInstruction& branch, std::size_t index, std::ostream& out) const {
    loadOperand(branch.left, "t0", out);
    loadOperand(branch.right, "t1", out);
    const auto [mnemonic, swapOperands] = branchWhenTrue(branch.op);
    const auto next = "branch_next_" + std::to_string(index);
    // Keep the conditional branch local even if the block it skips is large.
    out << "    " << mnemonic << (swapOperands ? " t1, t0, " : " t0, t1, ") << next << '\n';
    emitJump(branch.target, out);
    out << next << ":\n";
}

void RiscVEmitter::loadOperand(const Operand& operand, std::string_view reg, std::ostream& out) const {
    if (const auto* literal = std::get_if<Immediate>(&operand)) {
        out << "    li " << reg << ", " << literal->value << '\n';
        return;
    }

    const auto* variable = std::get_if<VariableRef>(&operand);
    const auto label = variable ? slotLabel(*variable) : slotLabel(std::get<TemporaryRef>(operand));
    out << "    la " << reg << ", " << label << '\n'
        << "    lw " << reg << ", 0(" << reg << ")\n";
}

void RiscVEmitter::storeResult(const Destination& destination, std::string_view reg, std::ostream& out) const {
    out << "    la t2, " << slotLabel(destination) << '\n'
        << "    sw " << reg << ", 0(t2)\n";
}

std::string RiscVEmitter::slotLabel(const Destination& destination) const {
    if (const auto* variable = std::get_if<VariableRef>(&destination)) {
        return "var_" + std::to_string(variable->id);
    }
    return "tmp_" + std::to_string(std::get<TemporaryRef>(destination).id);
}
