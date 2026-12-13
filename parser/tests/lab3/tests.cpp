#include "parser.hpp"
#include <iostream>

using namespace pascal::parser;
using T = TokenType;

namespace {
struct Item {
    T type;
    const char* text;
    int column;
};

template <std::size_t N>
void line(TokenStorage& input, int number, const Item (&items)[N]) {
    for (const Item& item : items) input.add({item.type, item.text, number, item.column});
}

void header(TokenStorage& input, const std::string& name) {
    input.add({T::PROGRAM, "program", 1, 1});
    input.add({T::IDENTIFIER, name, 1, 9});
    input.add({T::SEMICOLON, ";", 1, 14});
}

void footer(TokenStorage& input, int number) {
    line(input, number, {{T::END_KW, "end", 1}, {T::DOT, ".", 4}});
    input.add({T::END_OF_FILE, "EOF", number + 1, 1});
}

void mandatoryCase(TokenStorage& input, int n) {
    header(input, "Test" + std::to_string(n));
    if (n != 4) line(input, 2, {{T::CONST, "const", 1}});
    if (n == 1 || n == 3) {
        line(input, 3, {{T::IDENTIFIER, "Limit", 5}, {T::EQUAL, "=", 11}, {T::DECIMAL_INTEGER, "10", 13},
                        {T::SEMICOLON, ";", 15}});
    }
    if (n == 3) {
        line(input, 4, {{T::BEGIN_KW, "begin", 1}});
        line(input, 5, {{T::IDENTIFIER, "Limit", 5}, {T::ASSIGN, ":=", 11}, {T::DECIMAL_INTEGER, "20", 14}});
        footer(input, 6);
        return;
    }
    if (n == 4) {
        line(input, 2, {{T::VAR, "var", 1}});
        line(input, 3, {{T::IDENTIFIER, "x", 5}, {T::COLON, ":", 6}, {T::INTEGER_TYPE, "integer", 8},
                        {T::SEMICOLON, ";", 15}});
        line(input, 4, {{T::BEGIN_KW, "begin", 1}});
        line(input, 5, {{T::IDENTIFIER, "x", 5}, {T::ASSIGN, ":=", 7}, {T::DECIMAL_INTEGER, "5", 10},
                        {T::SEMICOLON, ";", 11}});
        line(input, 6, {{T::IF, "if", 5}, {T::IDENTIFIER, "x", 8}, {T::PLUS, "+", 10},
                        {T::DECIMAL_INTEGER, "1", 12}, {T::THEN, "then", 14}});
        line(input, 7, {{T::IDENTIFIER, "x", 9}, {T::ASSIGN, ":=", 11}, {T::DECIMAL_INTEGER, "0", 14}});
        footer(input, 8);
        return;
    }
    if (n == 1) {
        line(input, 4, {{T::IDENTIFIER, "Enabled", 5}, {T::EQUAL, "=", 13}, {T::IDENTIFIER, "true", 15},
                        {T::SEMICOLON, ";", 19}});
    } else {
        line(input, 3, {{T::IDENTIFIER, "Min", 5}, {T::EQUAL, "=", 9}, {T::MINUS, "-", 11},
                        {T::DECIMAL_INTEGER, "10", 12}, {T::SEMICOLON, ";", 14}});
        line(input, 4, {{T::IDENTIFIER, "Max", 5}, {T::EQUAL, "=", 9}, {T::DECIMAL_INTEGER, "100", 11},
                        {T::SEMICOLON, ";", 14}});
    }
    line(input, 5, {{T::VAR, "var", 1}});
    line(input, 6, {{T::IDENTIFIER, "x", 5}, {T::COMMA, ",", 6}, {T::IDENTIFIER, "y", 8},
                    {T::COLON, ":", 9}, {T::INTEGER_TYPE, "integer", 11}, {T::SEMICOLON, ";", 18}});
    if (n == 1) {
        line(input, 7, {{T::IDENTIFIER, "flag", 5}, {T::COLON, ":", 9}, {T::BOOLEAN_TYPE, "boolean", 11},
                        {T::SEMICOLON, ";", 18}});
        line(input, 8, {{T::BEGIN_KW, "begin", 1}});
        line(input, 9, {{T::IDENTIFIER, "x", 5}, {T::ASSIGN, ":=", 7}, {T::DECIMAL_INTEGER, "5", 10},
                        {T::PLUS, "+", 12}, {T::DECIMAL_INTEGER, "2", 14}, {T::SEMICOLON, ";", 15}});
        line(input, 10, {{T::IDENTIFIER, "flag", 5}, {T::ASSIGN, ":=", 10}, {T::LEFT_PAREN, "(", 13},
                         {T::IDENTIFIER, "x", 14}, {T::LESS, "<", 16}, {T::IDENTIFIER, "Limit", 18},
                         {T::RIGHT_PAREN, ")", 23}, {T::AND, "and", 25}, {T::IDENTIFIER, "Enabled", 29},
                         {T::SEMICOLON, ";", 36}});
        line(input, 12, {{T::IF, "if", 5}, {T::IDENTIFIER, "flag", 8}, {T::THEN, "then", 13}});
        line(input, 13, {{T::IDENTIFIER, "y", 9}, {T::ASSIGN, ":=", 11}, {T::IDENTIFIER, "x", 14},
                         {T::STAR, "*", 16}, {T::DECIMAL_INTEGER, "2", 18}});
        line(input, 14, {{T::ELSE, "else", 5}});
        line(input, 15, {{T::IDENTIFIER, "y", 9}, {T::ASSIGN, ":=", 11}, {T::DECIMAL_INTEGER, "0", 14}});
        footer(input, 16);
    } else {
        line(input, 7, {{T::BEGIN_KW, "begin", 1}});
        line(input, 8, {{T::IDENTIFIER, "x", 5}, {T::ASSIGN, ":=", 7}, {T::DECIMAL_INTEGER, "25", 10},
                        {T::SEMICOLON, ";", 12}});
        line(input, 10, {{T::IF, "if", 5}, {T::IDENTIFIER, "x", 8}, {T::GREATER_EQUAL, ">=", 10},
                         {T::IDENTIFIER, "Min", 13}, {T::THEN, "then", 17}});
        line(input, 11, {{T::BEGIN_KW, "begin", 5}});
        line(input, 12, {{T::IF, "if", 9}, {T::IDENTIFIER, "x", 12}, {T::LESS_EQUAL, "<=", 14},
                         {T::IDENTIFIER, "Max", 17}, {T::THEN, "then", 21}});
        line(input, 13, {{T::BEGIN_KW, "begin", 9}});
        line(input, 14, {{T::IDENTIFIER, "y", 13}, {T::ASSIGN, ":=", 15}, {T::IDENTIFIER, "x", 18},
                         {T::PLUS, "+", 20}, {T::DECIMAL_INTEGER, "1", 22}, {T::SEMICOLON, ";", 23}});
        line(input, 15, {{T::IDENTIFIER, "x", 13}, {T::ASSIGN, ":=", 15}, {T::IDENTIFIER, "y", 18},
                         {T::STAR, "*", 20}, {T::DECIMAL_INTEGER, "2", 22}});
        line(input, 16, {{T::END_KW, "end", 9}});
        line(input, 17, {{T::ELSE, "else", 9}});
        line(input, 18, {{T::IDENTIFIER, "y", 13}, {T::ASSIGN, ":=", 15}, {T::IDENTIFIER, "Max", 18}});
        line(input, 19, {{T::END_KW, "end", 5}});
        line(input, 20, {{T::ELSE, "else", 5}});
        line(input, 21, {{T::IDENTIFIER, "y", 9}, {T::ASSIGN, ":=", 11}, {T::IDENTIFIER, "Min", 14},
                         {T::SEMICOLON, ";", 17}});
        line(input, 23, {{T::IF, "if", 5}, {T::IDENTIFIER, "y", 8}, {T::NOT_EQUAL, "<>", 10},
                         {T::DECIMAL_INTEGER, "0", 13}, {T::THEN, "then", 15}});
        line(input, 24, {{T::IDENTIFIER, "x", 9}, {T::ASSIGN, ":=", 11}, {T::IDENTIFIER, "x", 14},
                         {T::IDENTIFIER, "div", 16}, {T::DECIMAL_INTEGER, "2", 20}});
        footer(input, 25);
    }
}

template <std::size_t N>
bool rejects(const Item (&items)[N], int column, const char* error) {
    TokenStorage input;
    header(input, "Extra");
    line(input, 2, items);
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
    line(input, 2, {{T::CONST, "const", 1}, {T::IDENTIFIER, "Min", 7}, {T::EQUAL, "=", 11},
                    {T::MINUS, "-", 13}, {T::DECIMAL_INTEGER, "$8000", 14}, {T::SEMICOLON, ";", 19}});
    line(input, 3, {{T::VAR, "var", 1}, {T::IDENTIFIER, "x", 5}, {T::COLON, ":", 6},
                    {T::INTEGER_TYPE, "integer", 8}, {T::SEMICOLON, ";", 15}});
    line(input, 4, {{T::BEGIN_KW, "begin", 1}});
    line(input, 5, {{T::IF, "if", 3}, {T::IDENTIFIER, "Min", 6}, {T::LESS, "<", 10},
                    {T::DECIMAL_INTEGER, "$7fff", 12}, {T::THEN, "then", 18}});
    line(input, 6, {{T::IDENTIFIER, "x", 5}, {T::ASSIGN, ":=", 7}, {T::DECIMAL_INTEGER, "$fF", 10}});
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

bool extra() {
    bool ok = hexCase(false);
    ok &= rejects({{T::CONST, "const", 1}, {T::IDENTIFIER, "x", 7}, {T::EQUAL, "=", 9},
                   {T::DECIMAL_INTEGER, "$8000", 11}}, 11, "вне диапазона");
    ok &= rejects({{T::CONST, "const", 1}, {T::IDENTIFIER, "x", 7}, {T::EQUAL, "=", 9},
                   {T::DECIMAL_INTEGER, "$1G", 11}}, 11, "некорректный целочисленный литерал");
    ok &= rejects({{T::BEGIN_KW,"begin",1}, {T::IF,"if",7}, {T::IDENTIFIER,"true",10},
                       {T::LESS,"<",15}, {T::DECIMAL_INTEGER,"5",17}}, 15, "операндов типа integer");
    ok &= rejects({{T::BEGIN_KW,"begin",1}, {T::IF,"if",7}, {T::DECIMAL_INTEGER,"1",10}, {T::LESS,"<",12},
                   {T::DECIMAL_INTEGER,"2",14}, {T::LESS,"<",16}, {T::DECIMAL_INTEGER,"3",18}}, 16, "цепочки");
    ok &= rejects({{T::BEGIN_KW,"begin",1}, {T::IF,"if",7}, {T::IDENTIFIER,"true",10},
                   {T::BEGIN_KW,"begin",15}}, 15, "'then'");
    ok &= rejects({{T::BEGIN_KW,"begin",1}, {T::IF,"if",7}, {T::IDENTIFIER,"true",10}, {T::THEN,"then",15},
                   {T::BEGIN_KW,"begin",20}, {T::END_KW,"end",26}, {T::SEMICOLON,";",29},
                   {T::ELSE,"else",31}}, 29, "перед 'else'");
    ok &= rejects({{T::CONST,"const",1}, {T::IDENTIFIER,"x",7}, {T::EQUAL,"=",9}, {T::DECIMAL_INTEGER,"1",11},
                   {T::SEMICOLON,";",12}, {T::VAR,"var",14}, {T::IDENTIFIER,"X",18}}, 18, "повторное объявление");
    ok &= rejects({{T::CONST,"const",1}, {T::IDENTIFIER,"x",7}, {T::EQUAL,"=",9},
                   {T::DECIMAL_INTEGER,"32768",11}}, 11, "вне диапазона");
    Result result;
    Diagnostic diagnostic;
    TokenStorage nested;
    header(nested, "Extra");
    line(nested, 2, {{T::CONST,"const",1}, {T::IDENTIFIER,"x",7}, {T::EQUAL,"=",9}, {T::MINUS,"-",11},
                     {T::DECIMAL_INTEGER,"32768",12}, {T::SEMICOLON,";",17}});
    line(nested, 3, {{T::BEGIN_KW,"begin",1}, {T::IF,"if",7}, {T::NOT,"not",10}, {T::IDENTIFIER,"X",14},
                     {T::PLUS,"+",16}, {T::DECIMAL_INTEGER,"1",18}, {T::GREATER,">",20},
                     {T::DECIMAL_INTEGER,"0",22}, {T::THEN,"then",24}});
    line(nested, 4, {{T::IF,"if",1}, {T::IDENTIFIER,"x",4}, {T::EQUAL,"=",6}, {T::DECIMAL_INTEGER,"1",8},
                     {T::THEN,"then",10}, {T::BEGIN_KW,"begin",15}, {T::END_KW,"end",21}, {T::ELSE,"else",25},
                     {T::BEGIN_KW,"begin",30}, {T::END_KW,"end",36}});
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
        for (int i = 0; i <= count; ++i) input.add({T::BEGIN_KW, "begin", i + 2, 1});
        for (int i = 0; i < count; ++i) input.add({T::END_KW, "end", count + 3 + i, 1});
        footer(input, 2 * count + 3);
        const bool parsed = parse(input, result, diagnostic);
        if (count == MAX_STATEMENTS) ok &= parsed && ast.statementCount == count;
        else ok &= !parsed && diagnostic.line == count + 2 && ast.statementCount == 0;
    }
    return ok;
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    const std::string name = argv[1];
    if (name == "--extra") return extra() ? 0 : 1;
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
