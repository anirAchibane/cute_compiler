#pragma once

#include <iosfwd>
#include <vector>

#include "ast.hpp"
#include "ir.hpp"

void dumpTokens(const std::vector<Token>& tokens, std::ostream& out);
void dumpAst(const Program& program, std::ostream& out);
void dumpIR(const IRProgram& ir, std::ostream& out);
