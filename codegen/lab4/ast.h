#pragma once

#if __has_include("parser.hpp")
#include "parser.hpp"
#else
#include <iosfwd>
#include <string>
class TokenStorage;

namespace pascal::parser {

inline constexpr int MAX_SYMBOLS = 100;
inline constexpr int MAX_STATEMENTS = 100;
inline constexpr int MAX_VARIABLES = MAX_SYMBOLS;
inline constexpr int MAX_ASSIGNMENTS = MAX_STATEMENTS;
inline constexpr int NO_STATEMENT = -1;
inline constexpr int MAX_EXPRESSIONS = 1024;
inline constexpr int MAX_EXPRESSION_NESTING = 128;
inline constexpr int NO_EXPRESSION = -1;

inline constexpr int GLOBAL_SCOPE = -1;

enum class ValueType { Integer, Boolean, IntegerPointer, NoValue };
enum class SymbolKind { Variable, Constant, Parameter, Procedure };
enum class ExpressionKind { IntegerLiteral, BooleanLiteral, Variable, Constant, Address, Dereference, Unary, Binary };
enum class Operation {
    None, Positive, Negative, Add, Subtract, Multiply, Divide, Not, And, Or,
    Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual
};
enum class StatementKind { Assignment, Block, If, Call };

struct Symbol {
    std::string name;
    ValueType type = ValueType::Integer;
    int line = 0;
    int column = 0;
    SymbolKind kind = SymbolKind::Variable;
    int scope = GLOBAL_SCOPE;
    int value = 0;
    int parameterCount = 0;
    int body = NO_STATEMENT;
};

struct SymbolTable {
    Symbol entries[MAX_SYMBOLS];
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
    int nextArgument = NO_EXPRESSION;
};

struct Statement {
    StatementKind kind = StatementKind::Assignment;
    int target = -1;
    bool indirect = false;
    int expression = NO_EXPRESSION;
    int first = NO_STATEMENT;
    int alternative = NO_STATEMENT;
    int next = NO_STATEMENT;
};

struct Program {
    Expression expressions[MAX_EXPRESSIONS];
    int expressionCount = 0;
    Statement statements[MAX_STATEMENTS];
    int first = NO_STATEMENT;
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

#endif

const char* validate(const pascal::parser::Result& result);
bool generate(const pascal::parser::Result& result, const char* path);
