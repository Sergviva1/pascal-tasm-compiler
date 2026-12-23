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

void header(TokenStorage& input, bool several, bool boolean) {
    addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Demo", 9}, {TT::SEMICOLON, ";", 13}});
    addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}});
    if (several) {
        addLine(input, 2, {{TT::COMMA, ",", 6}, {TT::IDENTIFIER, "a", 8}, {TT::COMMA, ",", 9},
                           {TT::IDENTIFIER, "b", 11}, {TT::COMMA, ",", 12}, {TT::IDENTIFIER, "c", 14}});
    }
    const int colon = several ? 15 : 6;
    addLine(input, 2, {{TT::COLON, ":", colon}, {TT::INTEGER_TYPE, "integer", colon + 2},
                       {TT::SEMICOLON, ";", colon + 9}});
    if (boolean) {
        addLine(input, 3, {{TT::IDENTIFIER, "flag", 5}, {TT::COLON, ":", 9},
                           {TT::BOOLEAN_TYPE, "boolean", 11}, {TT::SEMICOLON, ";", 18}});
    }
    input.add({TT::BEGIN_KW, "begin", boolean ? 4 : 3, 1});
}

void startAssignment(TokenStorage& input, int line, const std::string& target = "x") {
    input.add({TT::IDENTIFIER, target, line, 3});
    input.add({TT::ASSIGN, ":=", line, 4 + static_cast<int>(target.size())});
}

void footer(TokenStorage& input, int line) {
    addLine(input, line, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
    input.add({TT::END_OF_FILE, "EOF", line + 1, 1});
}

void mandatoryCase(TokenStorage& input, int test) {
    header(input, test <= 2, test == 2 || test == 4);
    switch (test) {
        case 1:
            startAssignment(input, 4);
            addLine(input, 4, {{TT::IDENTIFIER, "a", 8}, {TT::PLUS, "+", 10}, {TT::IDENTIFIER, "b", 12},
                               {TT::STAR, "*", 14}, {TT::IDENTIFIER, "c", 16}, {TT::SEMICOLON, ";", 17}});
            startAssignment(input, 5);
            addLine(input, 5, {{TT::LEFT_PAREN, "(", 8}, {TT::IDENTIFIER, "a", 9}, {TT::PLUS, "+", 11},
                               {TT::IDENTIFIER, "b", 13}, {TT::RIGHT_PAREN, ")", 14}, {TT::STAR, "*", 16},
                               {TT::IDENTIFIER, "c", 18}});
            footer(input, 6);
            break;
        case 2:
            startAssignment(input, 5);
            addLine(input, 5, {{TT::IDENTIFIER, "a", 8}, {TT::MINUS, "-", 10}, {TT::IDENTIFIER, "B", 12},
                               {TT::MINUS, "-", 14}, {TT::IDENTIFIER, "c", 16}, {TT::SEMICOLON, ";", 17}});
            startAssignment(input, 6);
            addLine(input, 6, {{TT::MINUS, "-", 8}, {TT::DECIMAL_INTEGER, "32768", 9}, {TT::SEMICOLON, ";", 14}});
            startAssignment(input, 7);
            addLine(input, 7, {{TT::PLUS, "+", 8}, {TT::IDENTIFIER, "X", 9}, {TT::IDENTIFIER, "DiV", 11},
                               {TT::DECIMAL_INTEGER, "2", 15}, {TT::SEMICOLON, ";", 16}});
            startAssignment(input, 8, "flag");
            addLine(input, 8, {{TT::NOT, "not", 11}, {TT::IDENTIFIER, "FaLsE", 15}, {TT::AND, "and", 21},
                               {TT::IDENTIFIER, "true", 25}, {TT::OR, "or", 30}, {TT::IDENTIFIER, "false", 33}});
            footer(input, 9);
            break;
        case 3:
            startAssignment(input, 4);
            addLine(input, 4, {{TT::IDENTIFIER, "missing", 8}, {TT::PLUS, "+", 16}, {TT::DECIMAL_INTEGER, "1", 18}});
            footer(input, 5);
            break;
        case 4:
            startAssignment(input, 5);
            input.add({TT::IDENTIFIER, "flag", 5, 8});
            footer(input, 6);
            break;
    }
}

bool empty(const Result& result) {
    return result.symbols.count == 0 && result.program.statementCount == 0 && result.program.expressionCount == 0;
}

bool check(bool condition, const char* description) {
    if (!condition) std::cerr << "Не пройдена проверка: " << description << '\n';
    return condition;
}

bool literals(Result& result, Diagnostic& diagnostic) {
    struct Case {
        const char* text;
        bool negative;
        bool valid;
        int value;
    };
    const Case cases[] = {{"$00fF", false, true, 255}, {"$7fff", false, true, 32767},
                          {"$8000", true, true, -32768}, {"00032768", true, true, -32768},
                          {"$f", true, true, -15}, {"$8000", false, false, 0},
                          {"32769", true, false, 0}, {"$", false, false, 0}, {"$1G", false, false, 0}};
    bool ok = true;
    for (const Case& test : cases) {
        TokenStorage input;
        header(input, false, false);
        startAssignment(input, 4);
        if (test.negative) input.add({TT::MINUS, "-", 4, 8});
        const int column = test.negative ? 9 : 8;
        const TT type = test.text[0] == '$' ? TT::HEX_INTEGER : TT::DECIMAL_INTEGER;
        input.add({type, test.text, 4, column});
        footer(input, 5);
        const bool parsed = parse(input, result, diagnostic);
        if (!test.valid) {
            ok &= check(!parsed && empty(result) && diagnostic.line == 4 && diagnostic.column == column, test.text);
        } else if (check(parsed && diagnostic.message.empty(), test.text)) {
            const Program& ast = result.program;
            const Expression& root = ast.expressions[ast.statements[0].expression];
            if (test.negative && test.value != -32768) {
                ok &= check(root.kind == ExpressionKind::Unary && root.operation == Operation::Negative &&
                            ast.expressions[root.left].value == -test.value, test.text);
            } else {
                ok &= check(root.kind == ExpressionKind::IntegerLiteral && root.value == test.value, test.text);
            }
        } else {
            ok = false;
        }
    }
    return ok;
}

template <std::size_t N>
bool invalidAssignment(Result& result, Diagnostic& diagnostic, const std::string& target,
                       const Item (&items)[N], int column, const char* message, int line = 5) {
    TokenStorage input;
    header(input, false, true);
    startAssignment(input, 5, target);
    addLine(input, 5, items);
    footer(input, 6);
    return check(!parse(input, result, diagnostic) && empty(result) && diagnostic.line == line &&
                 diagnostic.column == column && diagnostic.message == message, message);
}

bool limits(Result& result, Diagnostic& diagnostic) {
    bool ok = true;
    for (const int extra : {0, 1}) {
        TokenStorage input;
        header(input, false, false);
        startAssignment(input, 4);
        for (int i = 0; i <= extra; ++i) input.add({TT::PLUS, "+", 4, 8 + i});
        for (int i = 0; i < MAX_EXPRESSIONS / 2; ++i) {
            const int column = 9 + extra + i * 4;
            if (i > 0) input.add({TT::PLUS, "+", 4, column - 2});
            input.add({TT::DECIMAL_INTEGER, "1", 4, column});
        }
        footer(input, 5);
        const bool parsed = parse(input, result, diagnostic);
        ok &= extra == 0 ? check(parsed && result.program.expressionCount == MAX_EXPRESSIONS, "лимит узлов")
                         : check(!parsed && empty(result) && diagnostic.message == "превышен лимит узлов выражений: 1024",
                                 "лимит узлов + 1");
    }
    for (const int extra : {0, 1}) {
        TokenStorage input;
        header(input, false, false);
        startAssignment(input, 4);
        const int count = MAX_EXPRESSION_NESTING + extra;
        for (int i = 0; i < count; ++i) input.add({TT::LEFT_PAREN, "(", 4, 8 + i});
        input.add({TT::DECIMAL_INTEGER, "1", 4, 8 + count});
        for (int i = 0; i < count; ++i) input.add({TT::RIGHT_PAREN, ")", 4, 9 + count + i});
        footer(input, 5);
        const bool parsed = parse(input, result, diagnostic);
        ok &= extra == 0 ? check(parsed && result.program.expressionCount == 1, "предел вложенности")
                         : check(!parsed && empty(result) && diagnostic.column == 8 + MAX_EXPRESSION_NESTING &&
                                 diagnostic.message == "превышен предел вложенности выражения: 128", "предел вложенности + 1");
    }
    return ok;
}

bool extraCases() {
    Result result;
    Diagnostic diagnostic;
    bool ok = literals(result, diagnostic);
    ok &= invalidAssignment(result, diagnostic, "y", {{TT::DECIMAL_INTEGER, "1", 8}}, 3, "имя 'y' не объявлено");
    ok &= invalidAssignment(result, diagnostic, "TrUe", {{TT::IDENTIFIER, "false", 11}},
                            3, "ожидалось имя получателя присваивания, получено 'TrUe'");
    ok &= invalidAssignment(result, diagnostic, "x", {{TT::IDENTIFIER, "DiV", 8}},
                            8, "ожидалось выражение, получено 'DiV'");
    ok &= invalidAssignment(result, diagnostic, "x", {{TT::IDENTIFIER, "divisor", 8}},
                            8, "имя 'divisor' не объявлено");
    ok &= invalidAssignment(result, diagnostic, "flag", {{TT::NOT, "not", 11}, {TT::IDENTIFIER, "x", 15}},
                            11, "операция 'not' требует операнда типа boolean");
    ok &= invalidAssignment(result, diagnostic, "x", {{TT::DECIMAL_INTEGER, "1", 8}, {TT::PLUS, "+", 10},
                                                      {TT::IDENTIFIER, "true", 12}},
                            10, "операция '+' требует операндов типа integer");
    ok &= invalidAssignment(result, diagnostic, "x", {{TT::LEFT_PAREN, "(", 8}, {TT::DECIMAL_INTEGER, "1", 9}},
                            1, "ожидалось ')', получено 'end'", 6);
    ok &= invalidAssignment(result, diagnostic, "x", {{TT::DECIMAL_INTEGER, "1", 8}, {TT::SLASH, "/", 10},
                                                      {TT::DECIMAL_INTEGER, "2", 12}},
                            10, "ожидалось 'end', получено '/'");
    ok &= invalidAssignment(result, diagnostic, "flag", {{TT::IDENTIFIER, "true", 11}, {TT::AND, "and", 16},
                                                         {TT::DECIMAL_INTEGER, "1", 20}},
                            16, "операция 'and' требует операндов типа boolean");
    ok &= invalidAssignment(result, diagnostic, "x", {{TT::DECIMAL_INTEGER, "1", 8}, {TT::PLUS, "+", 10}},
                            1, "ожидалось выражение, получено 'end'", 6);
    TokenStorage invalidType;
    addLine(invalidType, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Demo", 9}, {TT::SEMICOLON, ";", 13}});
    addLine(invalidType, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                             {TT::REAL_TYPE, "real", 8}, {TT::SEMICOLON, ";", 12}});
    invalidType.add({TT::BEGIN_KW, "begin", 3, 1});
    footer(invalidType, 4);
    ok &= check(!parse(invalidType, result, diagnostic) && empty(result) && diagnostic.line == 2 &&
                diagnostic.column == 8 && diagnostic.message == "ожидалось 'integer' или 'boolean', получено 'real'",
                "недопустимый тип объявления");
    ok &= limits(result, diagnostic);
    return ok;
}
}

int main(int argc, char* argv[]) {
    if (argc != 2) return 1;
    const std::string name = argv[1];
    if (name == "--extra") return extraCases() ? 0 : 1;
    if (name.size() != 2 || name[0] != 'T' || name[1] < '1' || name[1] > '4') return 1;

    TokenStorage input;
    mandatoryCase(input, name[1] - '0');
    Result result;
    Diagnostic diagnostic;
    if (parse(input, result, diagnostic)) {
        printResult(std::cout, result);
        return 0;
    }
    if (!empty(result)) return 1;
    printDiagnostic(std::cerr, diagnostic);
    return 3;
}
