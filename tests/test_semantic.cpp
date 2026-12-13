#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "parser.hpp"
#include "semantic.hpp"

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

Program parse(const std::string& source) {
    return Parser(Lexer(source).tokenize()).parseProgram();
}

const Expr& printValue(const Stmt& statement) {
    return *std::get<PrintStmt>(statement.node).value;
}

void expectError(Program& program, SourceLocation expected, const std::string& message) {
    try {
        SemanticAnalyzer().analyze(program);
    } catch (const CompileError& error) {
        const auto actual = error.location();
        require(actual.line == expected.line && actual.column == expected.column, "Wrong location for " + message);
        require(std::string(error.what()).find(message) != std::string::npos, "Unexpected message: " + std::string(error.what()));
        return;
    }
    throw std::runtime_error("Expected a semantic error: " + message);
}

void checkBindings() {
    auto program = parse("LET x = 2 + 3 * 4\nLET x = x + 1\nLET X = x\nPRINT -X");
    const auto symbols = SemanticAnalyzer().analyze(program);
    require(symbols.variables().size() == 2, "Each distinct name should have one variable slot");
    require(symbols.findVariable("x") == SymbolId{0} && symbols.findVariable("X") == SymbolId{1},
        "IDs should follow source order and respect case");
    require(!symbols.findVariable("missing"), "An unknown name should have no ID");
    const auto& first = symbols.variables().front();
    require(first.name == "x" && first.firstIntroduction.line == 0 && first.firstIntroduction.column == 4,
        "Reassignment should preserve the original variable location");

    const auto& introduction = std::get<LetStmt>(program.statements[0].node);
    const auto& add = std::get<BinaryExpr>(introduction.value->node);
    const auto& multiply = std::get<BinaryExpr>(add.right->node);
    require(introduction.symbolId == SymbolId{0} && add.op == PLUS && multiply.op == ASTERISK
        && add.left->literalValue == 2 && multiply.left->literalValue == 3 && multiply.right->literalValue == 4,
        "Analysis should preserve precedence and annotate all three literals");

    const auto& reassignment = std::get<LetStmt>(program.statements[1].node);
    const auto& sum = std::get<BinaryExpr>(reassignment.value->node);
    require(reassignment.symbolId == SymbolId{0} && std::get<VariableExpr>(sum.left->node).symbolId == SymbolId{0},
        "Reassignment and its variable read should bind to the first slot");

    const auto& output = printValue(program.statements[3]);
    const auto& unary = std::get<UnaryExpr>(output.node);
    require(unary.op == MINUS && !output.literalValue && std::get<VariableExpr>(unary.operand->node).symbolId == SymbolId{1},
        "A sign applied to a variable should preserve the operation and bind its operand");
}

void checkLiterals() {
    auto program = parse("PRINT 2147483647\nPRINT -2147483648\nPRINT +42\nPRINT -000\nPRINT 2147483647 + 1\nPRINT 5 / 0");
    const auto symbols = SemanticAnalyzer().analyze(program);
    require(symbols.variables().empty(), "PRINT expressions should introduce no variables");
    require(printValue(program.statements[0]).literalValue == std::numeric_limits<std::int32_t>::max(),
        "The largest positive integer should be accepted");
    const auto& minimum = printValue(program.statements[1]);
    require(minimum.literalValue == std::numeric_limits<std::int32_t>::min()
        && !std::get<UnaryExpr>(minimum.node).operand->literalValue,
        "The minimum integer should be stored on the signed expression");
    require(printValue(program.statements[2]).literalValue == 42 && printValue(program.statements[3]).literalValue == 0,
        "Explicit plus and signed zero should be accepted");
    require(!printValue(program.statements[4]).literalValue && !printValue(program.statements[5]).literalValue,
        "Binary arithmetic should remain available for lowering");
}

void checkErrors() {
    struct ErrorCase {
        const char* source;
        SourceLocation location;
        const char* message;
    };
    const ErrorCase cases[] = {
        {"LET x = x + 1", {0, 8}, "Variable 'x'"},
        {"PRINT x\nLET x = 1", {0, 6}, "Variable 'x'"},
        {"PRINT 2147483648", {0, 6}, "outside the signed 32-bit range"},
        {"PRINT +2147483648", {0, 7}, "outside the signed 32-bit range"},
        {"PRINT 1 - 2147483648", {0, 10}, "outside the signed 32-bit range"},
    };
    for (const auto& test : cases) {
        auto program = parse(test.source);
        expectError(program, test.location, test.message);
    }

    auto program = parse("LET x = 1\nPRINT missing");
    expectError(program, {1, 6}, "Variable 'missing'");
    const auto& assignment = std::get<LetStmt>(program.statements.front().node);
    require(!assignment.symbolId && !assignment.value->literalValue, "A failed analysis should leave the AST untouched");
    program.statements.pop_back();
    require(SemanticAnalyzer().analyze(program).findVariable("x") == SymbolId{0} && assignment.symbolId == SymbolId{0},
        "Retrying with valid statements should publish the annotations");
}

}  // namespace

int main() {
    try {
        checkBindings();
        checkLiterals();
        checkErrors();
        std::cout << "Semantic analysis tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
