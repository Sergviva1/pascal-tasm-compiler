#pragma once

#include <string>

const int CAPACITY = 100;
const int EXPRESSION_CAPACITY = 1024;
const int MAX_EXPRESSION_DEPTH = 64;

enum ExpressionKind
{
    NUMBER,
    VARIABLE,
    POS, NEG,
    ADD, SUB, MUL, DIVIDE, MOD,
    EQ, NE, LT, LE, GT, GE
};

struct Expression
{
    ExpressionKind kind;
    int number = 0;
    std::string name;
    int left = -1;
    int right = -1;
};

enum StatementKind { ASSIGN, PROC_BEGIN, PROC_END, CALL, IF_BEGIN, OTHERWISE, IF_END };

struct Statement
{
    StatementKind kind = ASSIGN;
    std::string target;
    std::string pointer;
    int expression = -1;
};

struct Program
{
    std::string variables[CAPACITY];
    int variableCount = 0;
    std::string constants[CAPACITY];
    int values[CAPACITY]{};
    int constantCount = 0;
    Statement statements[CAPACITY]{};
    int statementCount = 0;
    Expression expressions[EXPRESSION_CAPACITY]{};
    int expressionCount = 0;
};

const char* validate(const Program& program);
bool generate(const Program& program, const char* path);
