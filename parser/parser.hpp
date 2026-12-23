#pragma once

#include "TokenStorage.h"
#include "ast_v2.hpp"
#include <iosfwd>
#include <string>

namespace pascal::parser {

struct Diagnostic {
    int line = 0;
    int column = 0;
    std::string message;
};

bool parse(const TokenStorage& tokens, Result& result, Diagnostic& diagnostic);
void printResult(std::ostream& out, const Result& result);
void printDiagnostic(std::ostream& out, const Diagnostic& diagnostic);

}
