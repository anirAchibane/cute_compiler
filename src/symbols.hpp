#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "diagnostic.hpp"

using SymbolId = std::size_t;
using LabelId = std::size_t;

struct VariableSymbol {
    std::string name;
    SourceLocation firstIntroduction;
};

class SymbolTable {
public:
    std::optional<SymbolId> findVariable(const std::string& name) const;
    SymbolId introduceVariable(const std::string& name, SourceLocation location);
    const std::vector<VariableSymbol>& variables() const noexcept;
    std::optional<LabelId> defineLabel(const std::string& name);
    std::optional<LabelId> findLabel(const std::string& name) const;
    std::size_t labelCount() const noexcept;

private:
    std::vector<VariableSymbol> variables_;
    std::unordered_map<std::string, SymbolId> idsByName_;
    std::unordered_map<std::string, LabelId> labelsByName_;
};
