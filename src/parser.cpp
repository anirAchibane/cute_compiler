#include "parser.hpp"

#include <stdexcept>
#include <utility>

Parser::Parser(std::vector<Token> tokens) : tokens(std::move(tokens)) {
    if (this->tokens.empty() || this->tokens.back().get_type() != ENDOF) {
        throw std::invalid_argument("Parser requires a token stream ending in ENDOF");
    }
}

Program Parser::parseProgram() {
    return {parseBlock(ENDOF)};
}

Block Parser::parseBlock(TokenType terminator) {
    Block statements;
    while (current().get_type() != terminator) {
        const auto type = current().get_type();
        if (type == NEWLINE) {
            advance();
            continue;
        }
        if (type == ENDOF || type == ENDIF || type == ENDWHILE) {
            const auto message = terminator == ENDOF
                ? std::string("Unexpected '") + tokenName(type) + "'"
                : std::string("Expected '") + tokenName(terminator) + "'";
            throw CompileError(message, current().get_location());
        }
        statements.push_back(parseStatement());
        expectStatementEnd();
    }
    return statements;
}

Stmt Parser::parseStatement() {
    switch (current().get_type()) {
        case LET:
            return parseLet();
        case PRINT:
            return parsePrint();
        case INPUT:
            return parseInput();
        case IF:
            return parseIf();
        case WHILE:
            return parseWhile();
        case LABEL:
            return parseLabel();
        case GOTO:
            return parseGoto();
        default:
            throw CompileError("Expected a statement", current().get_location());
    }
}

Stmt Parser::parseLet() {
    const auto location = advance().get_location();
    const auto& target = expect(IDENT, "Expected a variable name after 'LET'");
    expect(EQ, "Expected '=' after the assignment target");
    return {location, LetStmt{target.get_attribute(), target.get_location(), parseExpression()}};
}

Stmt Parser::parsePrint() {
    const auto location = advance().get_location();
    if (current().get_type() == STRING) {
        return {location, PrintStringStmt{advance().get_attribute()}};
    }
    return {location, PrintStmt{parseExpression()}};
}

Stmt Parser::parseInput() {
    const auto location = advance().get_location();
    const auto& target = expect(IDENT, "Expected a variable name after 'INPUT'");
    return {location, InputStmt{target.get_attribute(), target.get_location()}};
}

Stmt Parser::parseIf() {
    const auto location = advance().get_location();
    auto condition = parseCondition();
    expect(THEN, "Expected 'THEN' after the condition");
    expect(NEWLINE, "Expected a newline after 'THEN'");
    auto body = parseBlock(ENDIF);
    advance();
    return {location, IfStmt{std::move(condition), std::move(body)}};
}

Stmt Parser::parseWhile() {
    const auto location = advance().get_location();
    auto condition = parseCondition();
    expect(REPEAT, "Expected 'REPEAT' after the condition");
    expect(NEWLINE, "Expected a newline after 'REPEAT'");
    auto body = parseBlock(ENDWHILE);
    advance();
    return {location, WhileStmt{std::move(condition), std::move(body)}};
}

Stmt Parser::parseLabel() {
    const auto location = advance().get_location();
    const auto& name = expect(IDENT, "Expected a name after 'LABEL'");
    return {location, LabelStmt{name.get_attribute(), name.get_location()}};
}

Stmt Parser::parseGoto() {
    const auto location = advance().get_location();
    const auto& target = expect(IDENT, "Expected a target after 'GOTO'");
    return {location, GotoStmt{target.get_attribute(), target.get_location()}};
}

Condition Parser::parseCondition() {
    auto left = parseExpression();
    const auto op = current().get_type();
    switch (op) {
        case EQEQ:
        case NOTEQ:
        case LT:
        case LTEQ:
        case GT:
        case GTEQ:
            advance();
            return {op, std::move(left), parseExpression()};
        default:
            throw CompileError("Expected a comparison operator", current().get_location());
    }
}

ExprPtr Parser::parseExpression() {
    auto left = parseTerm();
    while (current().get_type() == PLUS || current().get_type() == MINUS) {
        const auto& op = advance();
        auto right = parseTerm();
        left = std::make_unique<Expr>(Expr{
            op.get_location(), BinaryExpr{op.get_type(), std::move(left), std::move(right)}
        });
    }
    return left;
}

ExprPtr Parser::parseTerm() {
    auto left = parseUnary();
    while (current().get_type() == ASTERISK || current().get_type() == SLASH) {
        const auto& op = advance();
        auto right = parseUnary();
        left = std::make_unique<Expr>(Expr{
            op.get_location(), BinaryExpr{op.get_type(), std::move(left), std::move(right)}
        });
    }
    return left;
}

ExprPtr Parser::parseUnary() {
    if (current().get_type() == PLUS || current().get_type() == MINUS) {
        const auto& op = advance();
        return std::make_unique<Expr>(Expr{
            op.get_location(), UnaryExpr{op.get_type(), parsePrimary()}
        });
    }
    return parsePrimary();
}

ExprPtr Parser::parsePrimary() {
    const auto& token = current();
    switch (token.get_type()) {
        case NUMBER:
            advance();
            return std::make_unique<Expr>(Expr{token.get_location(), IntegerExpr{token.get_attribute()}});
        case IDENT:
            advance();
            return std::make_unique<Expr>(Expr{token.get_location(), VariableExpr{token.get_attribute()}});
        default:
            throw CompileError("Expected an integer or identifier", token.get_location());
    }
}

const Token& Parser::current() const {
    return tokens[index];
}

const Token& Parser::advance() {
    const auto& token = current();
    if (token.get_type() != ENDOF) {
        ++index;
    }
    return token;
}

const Token& Parser::expect(TokenType type, const std::string& message) {
    if (current().get_type() != type) {
        throw CompileError(message, current().get_location());
    }
    return advance();
}

void Parser::expectStatementEnd() {
    if (current().get_type() != ENDOF) {
        expect(NEWLINE, "Expected end of statement");
    }
}
