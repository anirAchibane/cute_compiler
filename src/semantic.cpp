#include "semantic.hpp"

#include <charconv>
#include <limits>
#include <system_error>
#include <utility>

std::optional<SymbolId> SymbolTable::findVariable(const std::string& name) const {
    const auto entry = idsByName_.find(name);
    if (entry == idsByName_.end()) {
        return std::nullopt;
    }
    return entry->second;
}

SymbolId SymbolTable::introduceVariable(const std::string& name, SourceLocation location) {
    const auto [entry, inserted] = idsByName_.try_emplace(name, variables_.size());
    if (inserted) {
        try {
            variables_.push_back({entry->first, location});
        } catch (...) {
            idsByName_.erase(entry);
            throw;
        }
    }
    return entry->second;
}

const std::vector<VariableSymbol>& SymbolTable::variables() const noexcept {
    return variables_;
}

std::optional<LabelId> SymbolTable::defineLabel(const std::string& name) {
    const auto [entry, inserted] = labelsByName_.try_emplace(name, labelsByName_.size());
    if (!inserted) {
        return std::nullopt;
    }
    return entry->second;
}

std::optional<LabelId> SymbolTable::findLabel(const std::string& name) const {
    const auto entry = labelsByName_.find(name);
    if (entry == labelsByName_.end()) {
        return std::nullopt;
    }
    return entry->second;
}

std::size_t SymbolTable::labelCount() const noexcept {
    return labelsByName_.size();
}

struct SemanticAnalyzer::Analysis {
    SymbolTable symbols;
    std::vector<std::pair<std::optional<SymbolId>*, SymbolId>> bindings;
    std::vector<std::pair<Expr*, std::optional<std::int32_t>>> literalValues;
    std::vector<GotoStmt*> jumps;
};

SymbolTable SemanticAnalyzer::analyze(Program& program) const {
    Analysis analysis;
    analyzeBlock(program.statements, analysis);
    for (auto* jump : analysis.jumps) {
        const auto id = analysis.symbols.findLabel(jump->target);
        if (!id) {
            throw CompileError("Unknown label '" + jump->target + "'", jump->targetLocation);
        }
        analysis.bindings.emplace_back(&jump->labelId, *id);
    }

    // Publish annotations only after every statement has passed analysis.
    for (const auto& [field, id] : analysis.bindings) {
        *field = id;
    }
    for (const auto& [expression, value] : analysis.literalValues) {
        expression->literalValue = value;
    }
    return std::move(analysis.symbols);
}

void SemanticAnalyzer::analyzeBlock(Block& block, Analysis& analysis) const {
    for (auto& statement : block) {
        analyzeStatement(statement, analysis);
    }
}

void SemanticAnalyzer::analyzeStatement(Stmt& statement, Analysis& analysis) const {
    if (auto* assignment = std::get_if<LetStmt>(&statement.node)) {
        analyzeExpression(*assignment->value, analysis);
        const auto id = analysis.symbols.introduceVariable(assignment->target, assignment->targetLocation);
        analysis.bindings.emplace_back(&assignment->symbolId, id);
    } else if (auto* input = std::get_if<InputStmt>(&statement.node)) {
        const auto id = analysis.symbols.introduceVariable(input->target, input->targetLocation);
        analysis.bindings.emplace_back(&input->symbolId, id);
    } else if (auto* output = std::get_if<PrintStmt>(&statement.node)) {
        analyzeExpression(*output->value, analysis);
    } else if (auto* conditional = std::get_if<IfStmt>(&statement.node)) {
        analyzeConditionalBlock(conditional->condition, conditional->body, analysis);
    } else if (auto* loop = std::get_if<WhileStmt>(&statement.node)) {
        analyzeConditionalBlock(loop->condition, loop->body, analysis);
    } else if (auto* label = std::get_if<LabelStmt>(&statement.node)) {
        const auto id = analysis.symbols.defineLabel(label->name);
        if (!id) {
            throw CompileError("Duplicate label '" + label->name + "'", label->nameLocation);
        }
        analysis.bindings.emplace_back(&label->labelId, *id);
    } else if (auto* jump = std::get_if<GotoStmt>(&statement.node)) {
        analysis.jumps.push_back(jump);
    }
}

void SemanticAnalyzer::analyzeConditionalBlock(Condition& condition, Block& body, Analysis& analysis) const {
    analyzeExpression(*condition.left, analysis);
    analyzeExpression(*condition.right, analysis);
    analyzeBlock(body, analysis);
}

void SemanticAnalyzer::analyzeExpression(Expr& expression, Analysis& analysis) const {
    std::optional<std::int32_t> literalValue;
    if (const auto* integer = std::get_if<IntegerExpr>(&expression.node)) {
        literalValue = validateLiteral(integer->digits, false, expression.location);
    } else if (auto* variable = std::get_if<VariableExpr>(&expression.node)) {
        const auto id = analysis.symbols.findVariable(variable->name);
        if (!id) {
            throw CompileError("Variable '" + variable->name + "' is used before its introduction", expression.location);
        }
        analysis.bindings.emplace_back(&variable->symbolId, *id);
    } else if (const auto* unary = std::get_if<UnaryExpr>(&expression.node)) {
        auto& operand = *unary->operand;
        if (const auto* literal = std::get_if<IntegerExpr>(&operand.node)) {
            literalValue = validateLiteral(literal->digits, unary->op == MINUS, operand.location);
            analysis.literalValues.emplace_back(&operand, std::nullopt);
        } else {
            analyzeExpression(operand, analysis);
        }
    } else {
        const auto& binary = std::get<BinaryExpr>(expression.node);
        analyzeExpression(*binary.left, analysis);
        analyzeExpression(*binary.right, analysis);
    }
    analysis.literalValues.emplace_back(&expression, literalValue);
}

std::int32_t SemanticAnalyzer::validateLiteral(const std::string& digits, bool negative, SourceLocation location) const {
    std::uint64_t magnitude = 0;
    const auto* end = digits.data() + digits.size();
    const auto [last, error] = std::from_chars(digits.data(), end, magnitude);
    constexpr auto maxPositive = static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max());
    const auto maxMagnitude = maxPositive + (negative ? 1 : 0);
    if (error != std::errc{} || last != end || magnitude > maxMagnitude) {
        throw CompileError("Integer literal is outside the signed 32-bit range", location);
    }

    const auto value = static_cast<std::int64_t>(magnitude);
    return static_cast<std::int32_t>(negative ? -value : value);
}
