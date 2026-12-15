#include "parser.hpp"
#include <iostream>
#include <string>

using TT = TokenType;
using namespace pascal::parser;

namespace {
struct Item {
    TT type;
    const char* text;
    int column;
};

template <std::size_t N>
void addLine(TokenStorage& input, int line, const Item (&items)[N]) {
    for (const Item& item : items) input.add({item.type, item.text, line, item.column});
}

void header(TokenStorage& input, const std::string& name) {
    input.add({TT::PROGRAM, "program", 1, 1});
    input.add({TT::IDENTIFIER, name, 1, 9});
    input.add({TT::SEMICOLON, ";", 1, 14});
}

void footer(TokenStorage& input, int line) {
    addLine(input, line, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
    input.add({TT::END_OF_FILE, "EOF", line + 1, 1});
}

void mandatoryCase(TokenStorage& input, int test) {
    header(input, "Test" + std::to_string(test));
    if (test != 4) addLine(input, 2, {{TT::CONST, "const", 1}});
    if (test == 1 || test == 3) {
        addLine(input, 3, {{TT::IDENTIFIER, "Limit", 5}, {TT::EQUAL, "=", 11}, {TT::DECIMAL_INTEGER, "10", 13},
                           {TT::SEMICOLON, ";", 15}});
    }
    if (test == 3) {
        addLine(input, 4, {{TT::BEGIN_KW, "begin", 1}});
        addLine(input, 5, {{TT::IDENTIFIER, "Limit", 5}, {TT::ASSIGN, ":=", 11}, {TT::DECIMAL_INTEGER, "20", 14}});
        footer(input, 6);
        return;
    }
    if (test == 4) {
        addLine(input, 2, {{TT::VAR, "var", 1}});
        addLine(input, 3, {{TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6}, {TT::INTEGER_TYPE, "integer", 8},
                           {TT::SEMICOLON, ";", 15}});
        addLine(input, 4, {{TT::BEGIN_KW, "begin", 1}});
        addLine(input, 5, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::DECIMAL_INTEGER, "5", 10},
                           {TT::SEMICOLON, ";", 11}});
        addLine(input, 6, {{TT::IF, "if", 5}, {TT::IDENTIFIER, "x", 8}, {TT::PLUS, "+", 10},
                           {TT::DECIMAL_INTEGER, "1", 12}, {TT::THEN, "then", 14}});
        addLine(input, 7, {{TT::IDENTIFIER, "x", 9}, {TT::ASSIGN, ":=", 11}, {TT::DECIMAL_INTEGER, "0", 14}});
        footer(input, 8);
        return;
    }
    if (test == 1) {
        addLine(input, 4, {{TT::IDENTIFIER, "Enabled", 5}, {TT::EQUAL, "=", 13}, {TT::IDENTIFIER, "true", 15},
                           {TT::SEMICOLON, ";", 19}});
    } else {
        addLine(input, 3, {{TT::IDENTIFIER, "Min", 5}, {TT::EQUAL, "=", 9}, {TT::MINUS, "-", 11},
                           {TT::DECIMAL_INTEGER, "10", 12}, {TT::SEMICOLON, ";", 14}});
        addLine(input, 4, {{TT::IDENTIFIER, "Max", 5}, {TT::EQUAL, "=", 9}, {TT::DECIMAL_INTEGER, "100", 11},
                           {TT::SEMICOLON, ";", 14}});
    }
    addLine(input, 5, {{TT::VAR, "var", 1}});
    addLine(input, 6, {{TT::IDENTIFIER, "x", 5}, {TT::COMMA, ",", 6}, {TT::IDENTIFIER, "y", 8},
                       {TT::COLON, ":", 9}, {TT::INTEGER_TYPE, "integer", 11}, {TT::SEMICOLON, ";", 18}});
    if (test == 1) {
        addLine(input, 7, {{TT::IDENTIFIER, "flag", 5}, {TT::COLON, ":", 9}, {TT::BOOLEAN_TYPE, "boolean", 11},
                           {TT::SEMICOLON, ";", 18}});
        addLine(input, 8, {{TT::BEGIN_KW, "begin", 1}});
        addLine(input, 9, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::DECIMAL_INTEGER, "5", 10},
                           {TT::PLUS, "+", 12}, {TT::DECIMAL_INTEGER, "2", 14}, {TT::SEMICOLON, ";", 15}});
        addLine(input, 10, {{TT::IDENTIFIER, "flag", 5}, {TT::ASSIGN, ":=", 10}, {TT::LEFT_PAREN, "(", 13},
                            {TT::IDENTIFIER, "x", 14}, {TT::LESS, "<", 16}, {TT::IDENTIFIER, "Limit", 18},
                            {TT::RIGHT_PAREN, ")", 23}, {TT::AND, "and", 25}, {TT::IDENTIFIER, "Enabled", 29},
                            {TT::SEMICOLON, ";", 36}});
        addLine(input, 12, {{TT::IF, "if", 5}, {TT::IDENTIFIER, "flag", 8}, {TT::THEN, "then", 13}});
        addLine(input, 13, {{TT::IDENTIFIER, "y", 9}, {TT::ASSIGN, ":=", 11}, {TT::IDENTIFIER, "x", 14},
                            {TT::STAR, "*", 16}, {TT::DECIMAL_INTEGER, "2", 18}});
        addLine(input, 14, {{TT::ELSE, "else", 5}});
        addLine(input, 15, {{TT::IDENTIFIER, "y", 9}, {TT::ASSIGN, ":=", 11}, {TT::DECIMAL_INTEGER, "0", 14}});
        footer(input, 16);
    } else {
        addLine(input, 7, {{TT::BEGIN_KW, "begin", 1}});
        addLine(input, 8, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::DECIMAL_INTEGER, "25", 10},
                           {TT::SEMICOLON, ";", 12}});
        addLine(input, 10, {{TT::IF, "if", 5}, {TT::IDENTIFIER, "x", 8}, {TT::GREATER_EQUAL, ">=", 10},
                            {TT::IDENTIFIER, "Min", 13}, {TT::THEN, "then", 17}});
        addLine(input, 11, {{TT::BEGIN_KW, "begin", 5}});
        addLine(input, 12, {{TT::IF, "if", 9}, {TT::IDENTIFIER, "x", 12}, {TT::LESS_EQUAL, "<=", 14},
                            {TT::IDENTIFIER, "Max", 17}, {TT::THEN, "then", 21}});
        addLine(input, 13, {{TT::BEGIN_KW, "begin", 9}});
        addLine(input, 14, {{TT::IDENTIFIER, "y", 13}, {TT::ASSIGN, ":=", 15}, {TT::IDENTIFIER, "x", 18},
                            {TT::PLUS, "+", 20}, {TT::DECIMAL_INTEGER, "1", 22}, {TT::SEMICOLON, ";", 23}});
        addLine(input, 15, {{TT::IDENTIFIER, "x", 13}, {TT::ASSIGN, ":=", 15}, {TT::IDENTIFIER, "y", 18},
                            {TT::STAR, "*", 20}, {TT::DECIMAL_INTEGER, "2", 22}});
        addLine(input, 16, {{TT::END_KW, "end", 9}});
        addLine(input, 17, {{TT::ELSE, "else", 9}});
        addLine(input, 18, {{TT::IDENTIFIER, "y", 13}, {TT::ASSIGN, ":=", 15}, {TT::IDENTIFIER, "Max", 18}});
        addLine(input, 19, {{TT::END_KW, "end", 5}});
        addLine(input, 20, {{TT::ELSE, "else", 5}});
        addLine(input, 21, {{TT::IDENTIFIER, "y", 9}, {TT::ASSIGN, ":=", 11}, {TT::IDENTIFIER, "Min", 14},
                            {TT::SEMICOLON, ";", 17}});
        addLine(input, 23, {{TT::IF, "if", 5}, {TT::IDENTIFIER, "y", 8}, {TT::NOT_EQUAL, "<>", 10},
                            {TT::DECIMAL_INTEGER, "0", 13}, {TT::THEN, "then", 15}});
        addLine(input, 24, {{TT::IDENTIFIER, "x", 9}, {TT::ASSIGN, ":=", 11}, {TT::IDENTIFIER, "x", 14},
                            {TT::IDENTIFIER, "div", 16}, {TT::DECIMAL_INTEGER, "2", 20}});
        footer(input, 25);
    }
}

template <std::size_t N>
bool rejects(const Item (&items)[N], int column, const char* error) {
    TokenStorage input;
    header(input, "Extra");
    addLine(input, 2, items);
    footer(input, 3);
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic) && diagnostic.line == 2 && diagnostic.column == column &&
        diagnostic.message.find(error) != std::string::npos && result.symbols.count == 0 &&
        result.program.first == NO_STATEMENT && result.program.statementCount == 0 &&
        result.program.expressionCount == 0) return true;
    std::cerr << "Ожидалось: " << error << ", получено: ";
    printDiagnostic(std::cerr, diagnostic);
    return false;
}

bool hexCase(bool showResult) {
    TokenStorage input;
    header(input, "HexT1");
    addLine(input, 2, {{TT::CONST, "const", 1}, {TT::IDENTIFIER, "Min", 7}, {TT::EQUAL, "=", 11},
                       {TT::MINUS, "-", 13}, {TT::DECIMAL_INTEGER, "$8000", 14}, {TT::SEMICOLON, ";", 19}});
    addLine(input, 3, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                       {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15}});
    addLine(input, 4, {{TT::BEGIN_KW, "begin", 1}});
    addLine(input, 5, {{TT::IF, "if", 3}, {TT::IDENTIFIER, "Min", 6}, {TT::LESS, "<", 10},
                       {TT::DECIMAL_INTEGER, "$7fff", 12}, {TT::THEN, "then", 18}});
    addLine(input, 6, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::DECIMAL_INTEGER, "$fF", 10}});
    footer(input, 7);
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic)) {
        printDiagnostic(std::cerr, diagnostic);
        return false;
    }
    if (showResult) printResult(std::cout, result);
    const Program& ast = result.program;
    const Statement& condition = ast.statements[0];
    const Statement& assignment = ast.statements[1];
    if (result.symbols.entries[0].value != -32768 || condition.kind != StatementKind::If ||
        condition.first != 1 || condition.expression < 0 || assignment.expression < 0) return false;
    const Expression& comparison = ast.expressions[condition.expression];
    return comparison.operation == Operation::Less && comparison.right >= 0 &&
           ast.expressions[comparison.right].value == 32767 && ast.expressions[assignment.expression].value == 255;
}

bool extraCases() {
    bool ok = hexCase(false);
    ok &= rejects({{TT::CONST, "const", 1}, {TT::IDENTIFIER, "x", 7}, {TT::EQUAL, "=", 9},
                   {TT::DECIMAL_INTEGER, "$8000", 11}}, 11, "вне диапазона");
    ok &= rejects({{TT::CONST, "const", 1}, {TT::IDENTIFIER, "x", 7}, {TT::EQUAL, "=", 9},
                   {TT::DECIMAL_INTEGER, "$1G", 11}}, 11, "некорректный целочисленный литерал");
    ok &= rejects({{TT::BEGIN_KW, "begin", 1}, {TT::IF, "if", 7}, {TT::IDENTIFIER, "true", 10},
                   {TT::LESS, "<", 15}, {TT::DECIMAL_INTEGER, "5", 17}}, 15, "операндов типа integer");
    ok &= rejects({{TT::BEGIN_KW, "begin", 1}, {TT::IF, "if", 7}, {TT::DECIMAL_INTEGER, "1", 10},
                   {TT::LESS, "<", 12},
                   {TT::DECIMAL_INTEGER, "2", 14}, {TT::LESS, "<", 16},
                   {TT::DECIMAL_INTEGER, "3", 18}}, 16, "цепочки");
    ok &= rejects({{TT::BEGIN_KW, "begin", 1}, {TT::IF, "if", 7}, {TT::IDENTIFIER, "true", 10},
                   {TT::BEGIN_KW, "begin", 15}}, 15, "'then'");
    ok &= rejects({{TT::BEGIN_KW, "begin", 1}, {TT::IF, "if", 7}, {TT::IDENTIFIER, "true", 10},
                   {TT::THEN, "then", 15},
                   {TT::BEGIN_KW, "begin", 20}, {TT::END_KW, "end", 26}, {TT::SEMICOLON, ";", 29},
                   {TT::ELSE, "else", 31}}, 29, "перед 'else'");
    ok &= rejects({{TT::CONST, "const", 1}, {TT::IDENTIFIER, "x", 7}, {TT::EQUAL, "=", 9},
                   {TT::DECIMAL_INTEGER, "1", 11},
                   {TT::SEMICOLON, ";", 12}, {TT::VAR, "var", 14},
                   {TT::IDENTIFIER, "X", 18}}, 18, "повторное объявление");
    ok &= rejects({{TT::CONST, "const", 1}, {TT::IDENTIFIER, "x", 7}, {TT::EQUAL, "=", 9},
                   {TT::DECIMAL_INTEGER, "32768", 11}}, 11, "вне диапазона");
    Result result;
    Diagnostic diagnostic;
    TokenStorage nested;
    header(nested, "Extra");
    addLine(nested, 2, {{TT::CONST, "const", 1}, {TT::IDENTIFIER, "x", 7}, {TT::EQUAL, "=", 9},
                        {TT::MINUS, "-", 11},
                        {TT::DECIMAL_INTEGER, "32768", 12}, {TT::SEMICOLON, ";", 17}});
    addLine(nested, 3, {{TT::BEGIN_KW, "begin", 1}, {TT::IF, "if", 7}, {TT::NOT, "not", 10},
                        {TT::IDENTIFIER, "X", 14},
                        {TT::PLUS, "+", 16}, {TT::DECIMAL_INTEGER, "1", 18}, {TT::GREATER, ">", 20},
                        {TT::DECIMAL_INTEGER, "0", 22}, {TT::THEN, "then", 24}});
    addLine(nested, 4, {{TT::IF, "if", 1}, {TT::IDENTIFIER, "x", 4}, {TT::EQUAL, "=", 6},
                        {TT::DECIMAL_INTEGER, "1", 8},
                        {TT::THEN, "then", 10}, {TT::BEGIN_KW, "begin", 15}, {TT::END_KW, "end", 21},
                        {TT::ELSE, "else", 25},
                        {TT::BEGIN_KW, "begin", 30}, {TT::END_KW, "end", 36}});
    footer(nested, 5);
    if (!parse(nested, result, diagnostic)) {
        printDiagnostic(std::cerr, diagnostic);
        return false;
    }
    const Program& ast = result.program;
    ok &= result.symbols.entries[0].value == -32768 && ast.statementCount == 4 && ast.first == 0 &&
          ast.statements[0].first == 1 && ast.statements[0].alternative == NO_STATEMENT &&
          ast.statements[1].first == 2 && ast.statements[1].alternative == 3 &&
          ast.expressions[ast.statements[0].expression].operation == Operation::Not &&
          ast.expressions[ast.statements[1].expression].operation == Operation::Equal;
    for (int count = MAX_STATEMENTS; count <= MAX_STATEMENTS + 1; ++count) {
        TokenStorage input;
        header(input, "Extra");
        for (int i = 0; i <= count; ++i) input.add({TT::BEGIN_KW, "begin", i + 2, 1});
        for (int i = 0; i < count; ++i) input.add({TT::END_KW, "end", count + 3 + i, 1});
        footer(input, 2 * count + 3);
        const bool parsed = parse(input, result, diagnostic);
        if (count == MAX_STATEMENTS) ok &= parsed && ast.statementCount == count;
        else ok &= !parsed && diagnostic.line == count + 2 && ast.statementCount == 0;
    }
    return ok;
}
}

int main(int argc, char* argv[]) {
    if (argc != 2) return 1;
    const std::string name = argv[1];
    if (name == "--extra") return extraCases() ? 0 : 1;
    if (name == "--hex") return hexCase(true) ? 0 : 1;
    if (name.size() != 2 || name[0] != 'T' || name[1] < '1' || name[1] > '4') return 1;
    TokenStorage input;
    mandatoryCase(input, name[1] - '0');
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic)) {
        printDiagnostic(std::cerr, diagnostic);
        return 3;
    }
    printResult(std::cout, result);
    return 0;
}
