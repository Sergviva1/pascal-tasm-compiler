#pragma once

#include "TokenStorage.h"
#include <iosfwd>
#include <string>

namespace pascal::parser {

inline constexpr int MAX_VARIABLES = 100;
inline constexpr int MAX_ASSIGNMENTS = 100;
inline constexpr int MAX_EXPRESSIONS = 1024;
inline constexpr int MAX_EXPRESSION_NESTING = 128;
inline constexpr int NO_EXPRESSION = -1;

enum class ValueType { Integer, Boolean };
enum class ExpressionKind { IntegerLiteral, BooleanLiteral, Variable, Unary, Binary };
enum class Operation { None, Positive, Negative, Add, Subtract, Multiply, Divide, Not, And, Or };

struct Symbol {
    std::string name;
    ValueType type = ValueType::Integer;
    int line = 0;
    int column = 0;
};

struct SymbolTable {
    Symbol entries[MAX_VARIABLES];
    int count = 0;
};

struct Expression {
    ExpressionKind kind = ExpressionKind::IntegerLiteral;
    ValueType type = ValueType::Integer;
    int value = 0;
    int symbol = -1;
    Operation operation = Operation::None;
    int left = NO_EXPRESSION;
    int right = NO_EXPRESSION;
};

struct Assignment {
    int target = -1;
    int expression = NO_EXPRESSION;
};

struct Program {
    Expression expressions[MAX_EXPRESSIONS];
    int expressionCount = 0;
    Assignment statements[MAX_ASSIGNMENTS];
    int statementCount = 0;
};

struct Result {
    Program program;
    SymbolTable symbols;
};

struct Diagnostic {
    int line = 0;
    int column = 0;
    std::string message;
};

bool parse(const TokenStorage& tokens, Result& result, Diagnostic& diagnostic);
void printResult(std::ostream& out, const Result& result);
void printDiagnostic(std::ostream& out, const Diagnostic& diagnostic);

}
