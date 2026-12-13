#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "ir_generator.hpp"
#include "parser.hpp"
#include "semantic.hpp"

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

IRProgram lower(const std::string& source) {
    auto program = Parser(Lexer(source).tokenize()).parseProgram();
    const auto symbols = SemanticAnalyzer().analyze(program);
    return IRGenerator().generate(program, symbols);
}

void checkCheckpoint() {
    const auto ir = lower("LET x = 2 + 3 * 4\nPRINT x");
    require(ir.variables.size() == 1 && ir.variables[0].name == "x", "Expected the variable slot for x");
    require(ir.temporaryCount == 2 && ir.instructions.size() == 4, "Expected two temporaries and four instructions");

    const auto& mul = std::get<ArithmeticInstruction>(ir.instructions[0]);
    require(mul.op == ArithmeticOp::Mul && mul.destination.id == 0
        && std::get<Immediate>(mul.left).value == 3 && std::get<Immediate>(mul.right).value == 4,
        "Expected t0 = mul 3, 4");
    const auto& add = std::get<ArithmeticInstruction>(ir.instructions[1]);
    require(add.op == ArithmeticOp::Add && add.destination.id == 1
        && std::get<Immediate>(add.left).value == 2 && std::get<TemporaryRef>(add.right).id == 0,
        "Expected t1 = add 2, t0");
    const auto& copy = std::get<CopyInstruction>(ir.instructions[2]);
    require(std::get<VariableRef>(copy.destination).id == 0 && std::get<TemporaryRef>(copy.source).id == 1,
        "Expected x = copy t1");
    const auto& print = std::get<PrintIntInstruction>(ir.instructions[3]);
    require(std::get<VariableRef>(print.value).id == 0, "Expected print_int x");
}

void checkUnaryAndSignedLiterals() {
    const auto ir = lower("LET t0 = 0\nPRINT +t0\nPRINT -t0\nPRINT -2147483648");
    require(ir.variables.size() == 1 && ir.variables[0].name == "t0", "Expected the source variable named t0");
    require(ir.temporaryCount == 1 && ir.instructions.size() == 5, "Only negating the variable should use a temporary");

    const auto& copy = std::get<CopyInstruction>(ir.instructions[0]);
    require(std::get<VariableRef>(copy.destination).id == 0 && std::get<Immediate>(copy.source).value == 0,
        "Expected zero as a literal assignment");
    const auto& positive = std::get<PrintIntInstruction>(ir.instructions[1]);
    require(std::get<VariableRef>(positive.value).id == 0, "Unary plus should pass the variable through");
    const auto& negation = std::get<ArithmeticInstruction>(ir.instructions[2]);
    require(negation.op == ArithmeticOp::Sub && negation.destination.id == 0
        && std::get<Immediate>(negation.left).value == 0 && std::get<VariableRef>(negation.right).id == 0,
        "Unary minus should subtract the variable from zero into a distinct temporary slot");
    const auto& negative = std::get<PrintIntInstruction>(ir.instructions[3]);
    require(std::get<TemporaryRef>(negative.value).id == 0, "Expected the negated temporary as the print operand");
    const auto& minimum = std::get<PrintIntInstruction>(ir.instructions[4]);
    require(std::get<Immediate>(minimum.value).value == std::numeric_limits<std::int32_t>::min(),
        "The minimum signed integer should be a single immediate");
}

void checkBinaryOrder() {
    const auto ir = lower("PRINT 8 - 3 - 1\nPRINT 8 / 2 / 0");
    require(ir.temporaryCount == 4 && ir.instructions.size() == 6, "Expected an instruction for each operation and print");

    const auto& firstSub = std::get<ArithmeticInstruction>(ir.instructions[0]);
    const auto& secondSub = std::get<ArithmeticInstruction>(ir.instructions[1]);
    require(firstSub.op == ArithmeticOp::Sub && firstSub.destination.id == 0
        && std::get<Immediate>(firstSub.left).value == 8 && std::get<Immediate>(firstSub.right).value == 3
        && secondSub.op == ArithmeticOp::Sub && secondSub.destination.id == 1
        && std::get<TemporaryRef>(secondSub.left).id == 0 && std::get<Immediate>(secondSub.right).value == 1,
        "Subtraction should preserve left associativity and operand order");
    require(std::get<TemporaryRef>(std::get<PrintIntInstruction>(ir.instructions[2]).value).id == 1,
        "Expected the second subtraction result before the division instructions");

    const auto& firstDiv = std::get<ArithmeticInstruction>(ir.instructions[3]);
    const auto& secondDiv = std::get<ArithmeticInstruction>(ir.instructions[4]);
    require(firstDiv.op == ArithmeticOp::Div && firstDiv.destination.id == 2
        && std::get<Immediate>(firstDiv.left).value == 8 && std::get<Immediate>(firstDiv.right).value == 2
        && secondDiv.op == ArithmeticOp::Div && secondDiv.destination.id == 3
        && std::get<TemporaryRef>(secondDiv.left).id == 2 && std::get<Immediate>(secondDiv.right).value == 0,
        "Division should preserve left associativity, including division by zero");
    require(std::get<TemporaryRef>(std::get<PrintIntInstruction>(ir.instructions[5]).value).id == 3,
        "Expected the result of the second division");
}

void checkVariableSlots() {
    const auto ir = lower("LET x = 1\nLET y = x\nLET x = y\nPRINT x");
    require(ir.variables.size() == 2 && ir.variables[0].name == "x" && ir.variables[1].name == "y",
        "IR variable indices should preserve the order of first introduction");
    require(ir.temporaryCount == 0 && ir.instructions.size() == 4, "Copies between variables should use no temporaries");
    const auto& introduction = std::get<CopyInstruction>(ir.instructions[1]);
    const auto& reassignment = std::get<CopyInstruction>(ir.instructions[2]);
    require(std::get<VariableRef>(introduction.destination).id == 1 && std::get<VariableRef>(introduction.source).id == 0
        && std::get<VariableRef>(reassignment.destination).id == 0 && std::get<VariableRef>(reassignment.source).id == 1,
        "Reassignment should use the original variable slot");
}

}  // namespace

int main() {
    try {
        checkCheckpoint();
        checkUnaryAndSignedLiterals();
        checkBinaryOrder();
        checkVariableSlots();
        std::cout << "IR generation tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
