#include "parser.hpp"
#include <iostream>

using namespace pascal::parser;
using TT = TokenType;

bool rejects(const Token (&tokens)[8], int count, int column, const std::string& message) {
    TokenStorage input;
    for (int i = 0; i < count; ++i) {
        if (!input.add(tokens[i])) return false;
    }
    Result result;
    Diagnostic diagnostic;
    const bool success = parse(input, result, diagnostic);
    printDiagnostic(std::cout, diagnostic);
    return !success && diagnostic.line == 1 && diagnostic.column == column &&
           diagnostic.message == message && result.symbols.count == 0 &&
           result.program.first == NO_STATEMENT && result.program.statementCount == 0 &&
           result.program.expressionCount == 0;
}

int main() {
    Token tokens[8] = {
        {TT::PROGRAM, "program", 1, 1}, {TT::IDENTIFIER, "Z", 1, 9}, {TT::SEMICOLON, ";", 1, 10},
        {TT::BEGIN_KW, "begin", 1, 12}, {TT::END_KW, "end", 1, 18}, {TT::DOT, ".", 1, 21},
        {TT::END_OF_FILE, "EOF", 1, 22}, {TT::IDENTIFIER, "extra", 1, 23}
    };
    bool ok = rejects(tokens, 0, 1, "ожидалось 'program', поток токенов исчерпан без END_OF_FILE");
    ok &= rejects(tokens, 4, 12, "ожидалось оператор, поток токенов исчерпан без END_OF_FILE");
    ok &= rejects(tokens, 6, 21, "ожидалось конец ввода, поток токенов исчерпан без END_OF_FILE");
    ok &= rejects(tokens, 8, 23, "лишний токен после конца ввода: 'extra'");
    tokens[3] = {TT::CONST, "const", 1, 12};
    tokens[4] = {TT::IDENTIFIER, "c", 1, 18};
    tokens[5] = {TT::EQUAL, "=", 1, 19};
    tokens[6] = {TT::HEX_INTEGER, "123", 1, 20};
    tokens[7] = {TT::END_OF_FILE, "EOF", 1, 23};
    ok &= rejects(tokens, 8, 20, "некорректный целочисленный литерал '123'");
    tokens[6].lexeme = "$";
    ok &= rejects(tokens, 8, 20, "пустой целочисленный литерал");
    tokens[6].lexeme = "$1G";
    ok &= rejects(tokens, 8, 20, "некорректный целочисленный литерал '$1G'");
    return ok ? 0 : 1;
}
