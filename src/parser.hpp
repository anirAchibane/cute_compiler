#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "ast.hpp"
#include "lexer.hpp"

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    Program parseProgram();

private:
    std::vector<Token> tokens;
    std::size_t index = 0;

    Block parseBlock(TokenType terminator);
    Stmt parseStatement();
    Stmt parseLet();
    Stmt parsePrint();
    Stmt parseInput();
    Stmt parseIf();
    Stmt parseWhile();
    Stmt parseLabel();
    Stmt parseGoto();

    Condition parseCondition();
    ExprPtr parseExpression();
    ExprPtr parseTerm();
    ExprPtr parseUnary();
    ExprPtr parsePrimary();

    const Token& current() const;
    const Token& advance();
    const Token& expect(TokenType type, const std::string& message);
    void expectStatementEnd();
};
