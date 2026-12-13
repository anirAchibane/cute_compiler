#pragma once

#include <iosfwd>
#include <string>
#include <string_view>

#include "ir.hpp"

class RiscVEmitter {
public:
    std::string emit(const IRProgram& ir) const;

private:
    void emitDataSection(const IRProgram& ir, std::ostream& out) const;
    void emitInstruction(const IRInstruction& instruction, std::size_t index, std::ostream& out) const;
    void emitBranch(const BranchFalseInstruction& branch, std::size_t index, std::ostream& out) const;
    void loadOperand(const Operand& operand, std::string_view reg, std::ostream& out) const;
    void storeResult(const Destination& destination, std::string_view reg, std::ostream& out) const;
    std::string slotLabel(const Destination& destination) const;
};
