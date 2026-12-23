#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "ast_loader.h"

using namespace std;

const char* readExpression(istringstream& row, Program& program, int& index, int depth)
{
    if (depth > MAX_EXPRESSION_DEPTH || program.expressionCount >= EXPRESSION_CAPACITY)
        return "expression storage or depth limit exceeded";
    string kind;
    if (!(row >> kind))
        return "missing expression operand";

    index = program.expressionCount++;
    Expression& node = program.expressions[index];
    if (kind == "NUMBER")
    {
        node.kind = NUMBER;
        const char* invalidNumber = "NUMBER node requires a decimal integer or a hexadecimal integer with $";
        string literal;
        if (!(row >> literal))
            return invalidNumber;

        size_t firstDigit = 0;
        bool negative = literal[0] == '-';
        if (literal[0] == '+' || literal[0] == '-')
            ++firstDigit;

        int base = 10;
        if (firstDigit < literal.size() && literal[firstDigit] == '$')
        {
            ++firstDigit;
            base = 16;
        }
        if (firstDigit == literal.size())
            return invalidNumber;

        int limit = 32767;
        if (negative)
            limit = 32768;

        int value = 0;
        for (size_t i = firstDigit; i < literal.size(); ++i)
        {
            char symbol = literal[i];
            int digit;
            if (symbol >= '0' && symbol <= '9')
                digit = symbol - '0';
            else if (symbol >= 'A' && symbol <= 'F')
                digit = symbol - 'A' + 10;
            else if (symbol >= 'a' && symbol <= 'f')
                digit = symbol - 'a' + 10;
            else
                return invalidNumber;

            if (digit >= base)
                return invalidNumber;
            if (value > (limit - digit) / base)
                return "integer literal is outside the signed 16-bit range";
            value = value * base + digit;
        }
        if (negative)
            value = -value;
        node.number = value;
        return nullptr;
    }
    if (kind == "VARIABLE")
    {
        node.kind = VARIABLE;
        if (!(row >> node.name) || node.name == "\"\"")
            return "VARIABLE node has no name";
        return nullptr;
    }
    if      (kind == "POS") node.kind = POS;
    else if (kind == "NEG") node.kind = NEG;
    else if (kind == "ADD") node.kind = ADD;
    else if (kind == "SUB") node.kind = SUB;
    else if (kind == "MUL") node.kind = MUL;
    else if (kind == "DIV") node.kind = DIVIDE;
    else if (kind == "MOD") node.kind = MOD;
    else if (kind == "EQ") node.kind = EQ;
    else if (kind == "NE") node.kind = NE;
    else if (kind == "LT") node.kind = LT;
    else if (kind == "LE") node.kind = LE;
    else if (kind == "GT") node.kind = GT;
    else if (kind == "GE") node.kind = GE;
    else return "unsupported expression kind";

    if (const char* error = readExpression(row, program, node.left, depth + 1))
        return error;
    if (node.kind == POS || node.kind == NEG)
        return nullptr;
    return readExpression(row, program, node.right, depth + 1);
}

bool loadAST(const char* path, Program& program)
{
    ifstream input(path);
    if (!input)
    {
        cerr << "Error: cannot open input file: " << path << '\n';
        return false;
    }

    program = Program{};
    string line;
    int lineNumber = 0;

    while (getline(input, line))
    {
        ++lineNumber;
        istringstream row(line);
        string command, extra;
        if (!(row >> command))
            continue;

        bool valid = false;
        const char* error = "invalid input format";

        if (command == "CONST")
        {
            string name;
            int index;
            if (program.constantCount >= CAPACITY)
                error = "too many constants";
            else if (!program.statementCount && (row >> name) && name != "\"\"")
            {
                error = readExpression(row, program, index, 1);
                if (!error)
                {
                    if (program.expressions[index].kind != NUMBER || (row >> extra))
                        error = "CONST requires a NUMBER";
                    else
                    {
                        program.constants[program.constantCount] = name;
                        program.values[program.constantCount++] = program.expressions[index].number;
                        --program.expressionCount;
                        valid = true;
                    }
                }
            }
        }
        else if (command == "VAR")
        {
            string name;
            valid = program.statementCount == 0 && bool(row >> name) && name != "\"\"" && !(row >> extra);
            if (valid && program.variableCount >= CAPACITY)
            {
                valid = false;
                error = "too many variables";
            }
            if (valid)
                program.variables[program.variableCount++] = name;
        }
        else
        {
            Statement statement;
            if (command == "SET") statement.kind = ASSIGN;
            else if (command == "PROC") statement.kind = PROC_BEGIN;
            else if (command == "ENDPROC") statement.kind = PROC_END;
            else if (command == "CALL") statement.kind = CALL;
            else if (command == "IF") statement.kind = IF_BEGIN;
            else if (command == "ELSE") statement.kind = OTHERWISE;
            else if (command == "ENDIF") statement.kind = IF_END;
            else
            {
                cerr << "Error at line " << lineNumber << ": unsupported statement\n";
                return false;
            }
            valid = true;
            if (command == "SET" || command == "PROC" || command == "CALL")
                valid = bool(row >> statement.target) && statement.target != "\"\"";
            if (valid && (command == "PROC" || command == "CALL") && (row >> extra))
                valid = extra == "REF" && bool(row >> statement.pointer) && statement.pointer != "\"\"";
            if (valid && (command == "SET" || command == "IF"))
                if (const char* reason = readExpression(row, program, statement.expression, 1))
                {
                    error = reason;
                    valid = false;
                }
            valid = valid && !(row >> extra);
            if (valid && program.statementCount >= CAPACITY)
            {
                valid = false;
                error = "too many statements";
            }
            if (valid)
                program.statements[program.statementCount++] = statement;
        }

        if (!valid)
        {
            cerr << "Error at line " << lineNumber << ": " << error << '\n';
            return false;
        }
    }

    if (input.bad())
        cerr << "Error: cannot read input file: " << path << '\n';

    return !input.bad();
}
