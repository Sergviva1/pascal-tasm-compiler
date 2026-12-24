#include "parser.hpp"
#include <fstream>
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

void mandatoryCase(TokenStorage& input, int test) {
    switch (test) {
        case 1:
            addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Basic", 9},
                               {TT::SEMICOLON, ";", 14}});
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15}});
            addLine(input, 3, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "DoubleIt", 11},
                               {TT::LEFT_PAREN, "(", 19}, {TT::IDENTIFIER, "n", 20}, {TT::COLON, ":", 21},
                               {TT::INTEGER_TYPE, "integer", 23}, {TT::RIGHT_PAREN, ")", 30},
                               {TT::SEMICOLON, ";", 31}});
            addLine(input, 4, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15}});
            addLine(input, 5, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 6, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::IDENTIFIER, "n", 10},
                               {TT::STAR, "*", 12}, {TT::DECIMAL_INTEGER, "2", 14}});
            addLine(input, 7, {{TT::END_KW, "end", 1}, {TT::SEMICOLON, ";", 4}});
            addLine(input, 8, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 9, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::DECIMAL_INTEGER, "3", 10},
                               {TT::SEMICOLON, ";", 11}});
            addLine(input, 10, {{TT::IDENTIFIER, "DoubleIt", 5}, {TT::LEFT_PAREN, "(", 13},
                                {TT::IDENTIFIER, "x", 14}, {TT::RIGHT_PAREN, ")", 15}});
            addLine(input, 11, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
            input.add({TT::END_OF_FILE, "EOF", 12, 1});
            break;
        case 2:
            addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Combined", 9},
                               {TT::SEMICOLON, ";", 17}});
            addLine(input, 2, {{TT::CONST, "const", 1}, {TT::IDENTIFIER, "Limit", 7}, {TT::EQUAL, "=", 13},
                               {TT::DECIMAL_INTEGER, "10", 15}, {TT::SEMICOLON, ";", 17}});
            addLine(input, 3, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15}});
            addLine(input, 4, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "Change", 11},
                               {TT::LEFT_PAREN, "(", 17}, {TT::IDENTIFIER, "p", 18}, {TT::COLON, ":", 19},
                               {TT::CARET, "^", 21}, {TT::INTEGER_TYPE, "integer", 22},
                               {TT::RIGHT_PAREN, ")", 29}, {TT::SEMICOLON, ";", 30}});
            addLine(input, 5, {{TT::PROCEDURE, "procedure", 5}, {TT::IDENTIFIER, "Step", 15},
                               {TT::LEFT_PAREN, "(", 19}, {TT::RIGHT_PAREN, ")", 20}, {TT::SEMICOLON, ";", 21}});
            addLine(input, 6, {{TT::BEGIN_KW, "begin", 5}});
            addLine(input, 7, {{TT::IF, "if", 9}, {TT::IDENTIFIER, "p", 12}, {TT::CARET, "^", 13},
                               {TT::LESS, "<", 15}, {TT::IDENTIFIER, "Limit", 17}, {TT::THEN, "then", 23}});
            addLine(input, 8, {{TT::BEGIN_KW, "begin", 9}});
            addLine(input, 9, {{TT::IDENTIFIER, "p", 13}, {TT::CARET, "^", 14}, {TT::ASSIGN, ":=", 16},
                               {TT::IDENTIFIER, "p", 19}, {TT::CARET, "^", 20}, {TT::PLUS, "+", 22},
                               {TT::DECIMAL_INTEGER, "1", 24}});
            addLine(input, 10, {{TT::END_KW, "end", 9}});
            addLine(input, 11, {{TT::ELSE, "else", 9}});
            addLine(input, 12, {{TT::IDENTIFIER, "p", 13}, {TT::CARET, "^", 14}, {TT::ASSIGN, ":=", 16},
                                {TT::DECIMAL_INTEGER, "0", 19}});
            addLine(input, 13, {{TT::END_KW, "end", 5}, {TT::SEMICOLON, ";", 8}});
            addLine(input, 14, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 15, {{TT::IDENTIFIER, "Step", 5}, {TT::LEFT_PAREN, "(", 9},
                                {TT::RIGHT_PAREN, ")", 10}});
            addLine(input, 16, {{TT::END_KW, "end", 1}, {TT::SEMICOLON, ";", 4}});
            addLine(input, 17, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 18, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::DECIMAL_INTEGER, "5", 10},
                                {TT::SEMICOLON, ";", 11}});
            addLine(input, 19, {{TT::IDENTIFIER, "Change", 5}, {TT::LEFT_PAREN, "(", 11},
                                {TT::AT, "@", 12}, {TT::IDENTIFIER, "x", 13}, {TT::RIGHT_PAREN, ")", 14}});
            addLine(input, 20, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
            input.add({TT::END_OF_FILE, "EOF", 21, 1});
            break;
        case 3:
            addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "ScopeError", 9},
                               {TT::SEMICOLON, ";", 19}});
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "Work", 11},
                               {TT::LEFT_PAREN, "(", 15}, {TT::RIGHT_PAREN, ")", 16}, {TT::SEMICOLON, ";", 17}});
            addLine(input, 3, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "temp", 5}, {TT::COLON, ":", 9},
                               {TT::INTEGER_TYPE, "integer", 11}, {TT::SEMICOLON, ";", 18}});
            addLine(input, 4, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 5, {{TT::IDENTIFIER, "temp", 5}, {TT::ASSIGN, ":=", 10},
                               {TT::DECIMAL_INTEGER, "1", 13}});
            addLine(input, 6, {{TT::END_KW, "end", 1}, {TT::SEMICOLON, ";", 4}});
            addLine(input, 7, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 8, {{TT::IDENTIFIER, "temp", 5}, {TT::ASSIGN, ":=", 10},
                               {TT::DECIMAL_INTEGER, "2", 13}});
            addLine(input, 9, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
            input.add({TT::END_OF_FILE, "EOF", 10, 1});
            break;
        case 4:
            addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "TypeError", 9},
                               {TT::SEMICOLON, ";", 18}});
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15}});
            addLine(input, 3, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "SetOne", 11},
                               {TT::LEFT_PAREN, "(", 17}, {TT::IDENTIFIER, "p", 18}, {TT::COLON, ":", 19},
                               {TT::CARET, "^", 21}, {TT::INTEGER_TYPE, "integer", 22},
                               {TT::RIGHT_PAREN, ")", 29}, {TT::SEMICOLON, ";", 30}});
            addLine(input, 4, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 5, {{TT::IDENTIFIER, "p", 5}, {TT::CARET, "^", 6}, {TT::ASSIGN, ":=", 8},
                               {TT::DECIMAL_INTEGER, "1", 11}});
            addLine(input, 6, {{TT::END_KW, "end", 1}, {TT::SEMICOLON, ";", 4}});
            addLine(input, 7, {{TT::BEGIN_KW, "begin", 1}});
            addLine(input, 8, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::DECIMAL_INTEGER, "0", 10},
                               {TT::SEMICOLON, ";", 11}});
            addLine(input, 9, {{TT::IDENTIFIER, "SetOne", 5}, {TT::LEFT_PAREN, "(", 11},
                               {TT::IDENTIFIER, "x", 12}, {TT::RIGHT_PAREN, ")", 13}});
            addLine(input, 10, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
            input.add({TT::END_OF_FILE, "EOF", 11, 1});
            break;
    }
}

bool checkScope() {
    TokenStorage input;
    mandatoryCase(input, 1);
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic)) return false;
    const Program& ast = result.program;
    const Symbol& procedure = result.symbols.entries[1];
    if (procedure.body < 0 || ast.first < 0) return false;
    const Statement& local = ast.statements[procedure.body];
    const Statement& global = ast.statements[ast.first];
    if (local.target != 3 || global.target != 0 || global.next < 0) return false;
    const Statement& call = ast.statements[global.next];
    return call.target == 1 && call.expression >= 0 && ast.expressions[call.expression].symbol == global.target;
}

bool checkCombined() {
    TokenStorage input;
    mandatoryCase(input, 2);
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic)) return false;
    const Program& ast = result.program;
    const Symbol* symbols = result.symbols.entries;
    const Statement* s = ast.statements;
    const Expression* e = ast.expressions;
    if (result.symbols.count != 5 || ast.statementCount != 7 || ast.expressionCount != 9) return false;
    if (symbols[0].value != 10 || symbols[2].body != 4 || symbols[2].parameterCount != 1 ||
        symbols[3].scope != 2 || symbols[4].scope != 2 || symbols[4].body != 0) return false;
    if (ast.first != 5 || s[5].target != 1 || s[5].next != 6 || s[6].target != 2 ||
        s[6].expression != 8 || e[8].kind != ExpressionKind::Address || e[8].symbol != 1) return false;
    if (s[4].kind != StatementKind::Call || s[4].target != 4 || s[4].expression != NO_EXPRESSION) return false;
    if (s[0].kind != StatementKind::If || s[0].expression != 2 || s[0].first != 1 || s[0].alternative != 3 ||
        s[1].kind != StatementKind::Block || s[1].first != 2) return false;
    if (e[2].operation != Operation::Less || e[2].type != ValueType::Boolean || e[2].left != 0 || e[2].right != 1 ||
        e[0].kind != ExpressionKind::Dereference || e[0].symbol != 3 || e[1].symbol != 0) return false;
    return s[2].indirect && s[2].target == 3 && s[2].expression == 5 && e[5].operation == Operation::Add &&
           e[3].symbol == 3 && s[3].indirect && s[3].target == 3 && s[3].expression == 6;
}

bool checkArguments() {
    TokenStorage input;
    addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Demo", 9}, {TT::SEMICOLON, ";", 13}});
    addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11}, {TT::LEFT_PAREN, "(", 12},
                       {TT::IDENTIFIER, "a", 13}, {TT::COMMA, ",", 14}, {TT::IDENTIFIER, "b", 15},
                       {TT::COLON, ":", 16}, {TT::INTEGER_TYPE, "integer", 18}, {TT::SEMICOLON, ";", 25},
                       {TT::IDENTIFIER, "flag", 27}, {TT::COLON, ":", 31}, {TT::BOOLEAN_TYPE, "boolean", 33},
                       {TT::RIGHT_PAREN, ")", 40}, {TT::SEMICOLON, ";", 41}});
    addLine(input, 3, {{TT::BEGIN_KW, "begin", 1}});
    addLine(input, 4, {{TT::IF, "if", 5}, {TT::IDENTIFIER, "flag", 8}, {TT::THEN, "then", 13},
                       {TT::IDENTIFIER, "P", 18}, {TT::LEFT_PAREN, "(", 19}, {TT::IDENTIFIER, "b", 20},
                       {TT::COMMA, ",", 21}, {TT::IDENTIFIER, "a", 23}, {TT::PLUS, "+", 25},
                       {TT::DECIMAL_INTEGER, "1", 27}, {TT::COMMA, ",", 28}, {TT::IDENTIFIER, "false", 30},
                       {TT::RIGHT_PAREN, ")", 35}});
    addLine(input, 5, {{TT::END_KW, "end", 1}, {TT::SEMICOLON, ";", 4}});
    addLine(input, 6, {{TT::BEGIN_KW, "begin", 1}});
    addLine(input, 7, {{TT::IDENTIFIER, "p", 5}, {TT::LEFT_PAREN, "(", 6}, {TT::DECIMAL_INTEGER, "1", 7},
                       {TT::COMMA, ",", 8}, {TT::DECIMAL_INTEGER, "2", 10}, {TT::COMMA, ",", 11},
                       {TT::IDENTIFIER, "true", 13}, {TT::RIGHT_PAREN, ")", 17}});
    addLine(input, 8, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
    input.add({TT::END_OF_FILE, "EOF", 9, 1});
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic)) return false;
    const Program& ast = result.program;
    if (result.symbols.entries[0].parameterCount != 3 || ast.first < 0) return false;
    int arg = ast.statements[ast.first].expression;
    for (int value = 1; value <= 2; ++value) {
        if (arg < 0 || ast.expressions[arg].value != value) return false;
        arg = ast.expressions[arg].nextArgument;
    }
    return arg >= 0 && ast.expressions[arg].type == ValueType::Boolean &&
           ast.expressions[arg].nextArgument == NO_EXPRESSION;
}

bool checkPointers() {
    TokenStorage input;
    addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Demo", 9}, {TT::SEMICOLON, ";", 13}});
    addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "p", 5}, {TT::COMMA, ",", 6},
                       {TT::IDENTIFIER, "q", 7}, {TT::COLON, ":", 8}, {TT::CARET, "^", 10},
                       {TT::INTEGER_TYPE, "integer", 11}, {TT::SEMICOLON, ";", 18}, {TT::IDENTIFIER, "x", 20},
                       {TT::COLON, ":", 21}, {TT::INTEGER_TYPE, "integer", 23}, {TT::SEMICOLON, ";", 30}});
    addLine(input, 3, {{TT::BEGIN_KW, "begin", 1}});
    addLine(input, 4, {{TT::IDENTIFIER, "p", 5}, {TT::ASSIGN, ":=", 7}, {TT::AT, "@", 10},
                       {TT::IDENTIFIER, "x", 11}, {TT::SEMICOLON, ";", 12}});
    addLine(input, 5, {{TT::IDENTIFIER, "q", 5}, {TT::ASSIGN, ":=", 7}, {TT::IDENTIFIER, "p", 10},
                       {TT::SEMICOLON, ";", 11}});
    addLine(input, 6, {{TT::IDENTIFIER, "q", 5}, {TT::CARET, "^", 6}, {TT::ASSIGN, ":=", 8},
                       {TT::HEX_INTEGER, "$ff", 11}, {TT::SEMICOLON, ";", 14}});
    addLine(input, 7, {{TT::IDENTIFIER, "x", 5}, {TT::ASSIGN, ":=", 7}, {TT::IDENTIFIER, "p", 10},
                       {TT::CARET, "^", 11}});
    addLine(input, 8, {{TT::END_KW, "end", 1}, {TT::DOT, ".", 4}});
    input.add({TT::END_OF_FILE, "EOF", 9, 1});
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic)) return false;
    const Program& ast = result.program;
    return ast.statementCount == 4 && ast.statements[2].indirect && ast.statements[2].target == 1 &&
           ast.statements[3].expression >= 0 &&
           ast.expressions[ast.statements[3].expression].kind == ExpressionKind::Dereference;
}

bool checkProcedureLimit() {
    for (int count = MAX_SYMBOLS; count <= MAX_SYMBOLS + 1; ++count) {
        TokenStorage input;
        addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Demo", 9}, {TT::SEMICOLON, ";", 13}});
        for (int i = 0; i < count; ++i) {
            input.add({TT::PROCEDURE, "procedure", i + 2, 1});
            input.add({TT::IDENTIFIER, "P" + std::to_string(i), i + 2, 11});
            input.add({TT::SEMICOLON, ";", i + 2, 15});
        }
        for (int i = 0; i < count; ++i) {
            addLine(input, count + i + 2, {{TT::BEGIN_KW, "begin", 1}, {TT::END_KW, "end", 7},
                                          {TT::SEMICOLON, ";", 10}});
        }
        const int line = count * 2 + 2;
        addLine(input, line, {{TT::BEGIN_KW, "begin", 1}, {TT::END_KW, "end", 7}, {TT::DOT, ".", 10}});
        input.add({TT::END_OF_FILE, "EOF", line + 1, 1});
        Result result;
        Diagnostic diagnostic;
        const bool ok = parse(input, result, diagnostic);
        if (count == MAX_SYMBOLS) {
            if (!ok || result.symbols.count != count) return false;
        } else if (ok || diagnostic.line != count + 1 || result.symbols.count != 0) return false;
    }
    return true;
}

bool rejects(int test) {
    TokenStorage input;
    addLine(input, 1, {{TT::PROGRAM, "program", 1}, {TT::IDENTIFIER, "Demo", 9}, {TT::SEMICOLON, ";", 13}});
    const char* error = "";
    switch (test) {
        case 1:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11},
                               {TT::LEFT_PAREN, "(", 12}, {TT::IDENTIFIER, "x", 13}, {TT::COLON, ":", 14},
                               {TT::INTEGER_TYPE, "integer", 16}, {TT::RIGHT_PAREN, ")", 23},
                               {TT::SEMICOLON, ";", 24}, {TT::VAR, "var", 26}, {TT::IDENTIFIER, "X", 30},
                               {TT::COLON, ":", 31}, {TT::INTEGER_TYPE, "integer", 33}, {TT::SEMICOLON, ";", 40}});
            error = "повторное объявление";
            break;
        case 2:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11},
                               {TT::LEFT_PAREN, "(", 12}, {TT::IDENTIFIER, "n", 13}, {TT::COLON, ":", 14},
                               {TT::INTEGER_TYPE, "integer", 16}, {TT::RIGHT_PAREN, ")", 23},
                               {TT::SEMICOLON, ";", 24}, {TT::BEGIN_KW, "begin", 26}, {TT::END_KW, "end", 32},
                               {TT::SEMICOLON, ";", 35}, {TT::BEGIN_KW, "begin", 37}, {TT::IDENTIFIER, "P", 43},
                               {TT::LEFT_PAREN, "(", 44}, {TT::RIGHT_PAREN, ")", 45}});
            error = "недостаточно аргументов";
            break;
        case 3:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11},
                               {TT::SEMICOLON, ";", 12}, {TT::BEGIN_KW, "begin", 14}, {TT::END_KW, "end", 20},
                               {TT::SEMICOLON, ";", 23}, {TT::BEGIN_KW, "begin", 25}, {TT::IDENTIFIER, "P", 31},
                               {TT::LEFT_PAREN, "(", 32}, {TT::DECIMAL_INTEGER, "1", 33},
                               {TT::RIGHT_PAREN, ")", 34}});
            error = "лишний аргумент";
            break;
        case 4:
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15},
                               {TT::BEGIN_KW, "begin", 17}, {TT::IDENTIFIER, "x", 23}, {TT::LEFT_PAREN, "(", 24},
                               {TT::RIGHT_PAREN, ")", 25}});
            error = "не является процедурой";
            break;
        case 5:
            addLine(input, 2, {{TT::CONST, "const", 1}, {TT::IDENTIFIER, "c", 7}, {TT::EQUAL, "=", 9},
                               {TT::DECIMAL_INTEGER, "1", 11}, {TT::SEMICOLON, ";", 12}, {TT::VAR, "var", 14},
                               {TT::IDENTIFIER, "p", 18}, {TT::COLON, ":", 19}, {TT::CARET, "^", 21},
                               {TT::INTEGER_TYPE, "integer", 22}, {TT::SEMICOLON, ";", 29},
                               {TT::BEGIN_KW, "begin", 31}, {TT::IDENTIFIER, "p", 37}, {TT::ASSIGN, ":=", 39},
                               {TT::AT, "@", 42}, {TT::IDENTIFIER, "c", 43}});
            error = "изменяемый integer";
            break;
        case 6:
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15},
                               {TT::BEGIN_KW, "begin", 17}, {TT::IDENTIFIER, "x", 23}, {TT::CARET, "^", 24},
                               {TT::ASSIGN, ":=", 26}, {TT::DECIMAL_INTEGER, "0", 29}});
            error = "разыменование";
            break;
        case 7:
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15},
                               {TT::BEGIN_KW, "begin", 17}, {TT::IDENTIFIER, "x", 23}, {TT::ASSIGN, ":=", 25},
                               {TT::IDENTIFIER, "x", 28}, {TT::CARET, "^", 29}});
            error = "разыменование";
            break;
        case 8:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11},
                               {TT::SEMICOLON, ";", 12}, {TT::BEGIN_KW, "begin", 14}, {TT::IDENTIFIER, "Q", 20},
                               {TT::LEFT_PAREN, "(", 21}, {TT::RIGHT_PAREN, ")", 22}, {TT::END_KW, "end", 24},
                               {TT::SEMICOLON, ";", 27}, {TT::PROCEDURE, "procedure", 29},
                               {TT::IDENTIFIER, "Q", 39}, {TT::SEMICOLON, ";", 40}});
            error = "не объявлено";
            break;
        case 9:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11},
                               {TT::SEMICOLON, ";", 12}, {TT::PROCEDURE, "procedure", 14},
                               {TT::IDENTIFIER, "Q", 24}, {TT::SEMICOLON, ";", 25}, {TT::BEGIN_KW, "begin", 27},
                               {TT::END_KW, "end", 33}, {TT::SEMICOLON, ";", 36}, {TT::BEGIN_KW, "begin", 38},
                               {TT::END_KW, "end", 44}, {TT::SEMICOLON, ";", 47}, {TT::BEGIN_KW, "begin", 49},
                               {TT::IDENTIFIER, "Q", 55}, {TT::LEFT_PAREN, "(", 56}, {TT::RIGHT_PAREN, ")", 57}});
            error = "не объявлено";
            break;
        case 10:
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "x", 5}, {TT::COLON, ":", 6},
                               {TT::INTEGER_TYPE, "integer", 8}, {TT::SEMICOLON, ";", 15},
                               {TT::PROCEDURE, "procedure", 17}, {TT::IDENTIFIER, "P", 27},
                               {TT::SEMICOLON, ";", 28}, {TT::BEGIN_KW, "begin", 30}, {TT::END_KW, "end", 36},
                               {TT::SEMICOLON, ";", 39}, {TT::BEGIN_KW, "begin", 41}, {TT::IDENTIFIER, "x", 47},
                               {TT::ASSIGN, ":=", 49}, {TT::IDENTIFIER, "P", 52}, {TT::LEFT_PAREN, "(", 53},
                               {TT::RIGHT_PAREN, ")", 54}});
            error = "не возвращает";
            break;
        case 11:
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "p", 5}, {TT::COLON, ":", 6},
                               {TT::CARET, "^", 8}, {TT::BOOLEAN_TYPE, "boolean", 9},
                               {TT::SEMICOLON, ";", 16}});
            error = "после '^'";
            break;
        case 12:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11},
                               {TT::SEMICOLON, ";", 12}, {TT::BEGIN_KW, "begin", 14}, {TT::END_KW, "end", 20},
                               {TT::SEMICOLON, ";", 23}, {TT::BEGIN_KW, "begin", 25}, {TT::IDENTIFIER, "P", 31},
                               {TT::END_KW, "end", 33}, {TT::DOT, ".", 36}});
            error = "нужны скобки";
            break;
        case 13:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "P", 11},
                               {TT::LEFT_PAREN, "(", 12}, {TT::IDENTIFIER, "a", 13}, {TT::COLON, ":", 14},
                               {TT::INTEGER_TYPE, "integer", 16}, {TT::SEMICOLON, ";", 23},
                               {TT::IDENTIFIER, "b", 25}, {TT::COLON, ":", 26},
                               {TT::BOOLEAN_TYPE, "boolean", 28}, {TT::RIGHT_PAREN, ")", 35},
                               {TT::SEMICOLON, ";", 36}, {TT::BEGIN_KW, "begin", 38}, {TT::END_KW, "end", 44},
                               {TT::SEMICOLON, ";", 47}, {TT::BEGIN_KW, "begin", 49}, {TT::IDENTIFIER, "P", 55},
                               {TT::LEFT_PAREN, "(", 56}, {TT::DECIMAL_INTEGER, "1", 57}, {TT::COMMA, ",", 58},
                               {TT::DECIMAL_INTEGER, "2", 60}, {TT::RIGHT_PAREN, ")", 61}});
            error = "аргумент 'b'";
            break;
        case 14:
            addLine(input, 2, {{TT::VAR, "var", 1}, {TT::IDENTIFIER, "p", 5}, {TT::COLON, ":", 6},
                               {TT::CARET, "^", 8}, {TT::INTEGER_TYPE, "integer", 9},
                               {TT::SEMICOLON, ";", 16}, {TT::BEGIN_KW, "begin", 18}, {TT::IDENTIFIER, "p", 24},
                               {TT::ASSIGN, ":=", 26}, {TT::DECIMAL_INTEGER, "1", 29}});
            error = "нельзя присвоить";
            break;
        case 15:
            addLine(input, 2, {{TT::PROCEDURE, "procedure", 1}, {TT::IDENTIFIER, "Bad", 11},
                               {TT::LEFT_PAREN, "(", 14}, {TT::IDENTIFIER, "x", 15}, {TT::COLON, ":", 16},
                               {TT::INTEGER_TYPE, "integer", 18}, {TT::SEMICOLON, ";", 25},
                               {TT::RIGHT_PAREN, ")", 26}, {TT::SEMICOLON, ";", 27}});
            error = "имя параметра";
            break;
    }
    input.add({TT::END_OF_FILE, "EOF", 3, 1});
    Result result;
    Diagnostic diagnostic;
    if (!parse(input, result, diagnostic) && diagnostic.line == 2 &&
        diagnostic.message.find(error) != std::string::npos && result.symbols.count == 0 &&
        result.program.first == NO_STATEMENT && result.program.statementCount == 0 &&
        result.program.expressionCount == 0) return true;
    std::cerr << "Ожидалось: " << error << ", получено: ";
    printDiagnostic(std::cerr, diagnostic);
    return false;
}

bool extraCases() {
    bool ok = checkScope() && checkCombined() && checkArguments() && checkPointers() && checkProcedureLimit();
    for (int i = 1; i <= 15; ++i) ok &= rejects(i);
    return ok;
}
}

int main(int argc, char* argv[]) {
    if (argc != 2 && argc != 3) return 1;
    const std::string name = argv[1];
    if (name == "--extra" && argc == 2) return extraCases() ? 0 : 1;
    if (name.size() != 2 || name[0] != 'T' || name[1] < '1' || name[1] > '4') return 1;
    TokenStorage input;
    mandatoryCase(input, name[1] - '0');
    Result result;
    Diagnostic diagnostic;
    const bool success = parse(input, result, diagnostic);
    if (success) printResult(std::cout, result);
    else printDiagnostic(std::cerr, diagnostic);
    if (argc == 3) {
        std::ofstream file(argv[2]);
        if (success) printResult(file, result);
        else printDiagnostic(file, diagnostic);
        file.close();
        if (!file) {
            std::cerr << "Не удалось записать файл: " << argv[2] << '\n';
            return 1;
        }
    }
    return success ? 0 : 3;
}
