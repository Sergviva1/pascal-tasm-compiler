#include <fstream>
#include <iostream>
#include <string>
#include "ast.h"

using namespace std;

const int STACK_SIZE = 256;
const int STACK_RESERVE = 96;
const int WORD_SIZE = 2;

int findVariable(const Program& program, const string& name)
{
    for (int i = 0; i < program.variableCount; ++i)
        if (program.variables[i] == name)
            return i;
    return -1;
}

int findConstant(const Program& program, const string& name)
{
    for (int i = 0; i < program.constantCount; ++i)
        if (program.constants[i] == name)
            return i;
    return -1;
}

bool isPointer(const Program& program, int procedure, const string& name)
{
    return procedure != -1 && !name.empty() && program.statements[procedure].pointer == name;
}

bool comparison(ExpressionKind kind)
{
    return kind >= EQ && kind <= GE;
}

int findProcedure(const Program& program, const string& name, int before)
{
    for (int i = 0; i < before; ++i)
        if (program.statements[i].kind == PROC_BEGIN && program.statements[i].target == name)
            return i;
    return -1;
}

const char* validateExpression(const Program& program, int index, int depth, int procedure)
{
    if (index < 0 || index >= program.expressionCount)
        return "missing or invalid expression operand";
    if (depth > MAX_EXPRESSION_DEPTH)
        return "expression depth limit exceeded";
    const Expression& expression = program.expressions[index];
    if (expression.kind == NUMBER)
    {
        if (expression.number < -32768 || expression.number > 32767)
            return "integer literal is outside the signed 16-bit range";
        return nullptr;
    }
    if (expression.kind == VARIABLE)
    {
        if (expression.name.empty())
            return "VARIABLE node has no name";
        if (findVariable(program, expression.name) == -1 &&
            findConstant(program, expression.name) == -1 && !isPointer(program, procedure, expression.name))
            return "unknown source variable";
        return nullptr;
    }
    if (expression.kind == POS || expression.kind == NEG)
        return validateExpression(program, expression.left, depth + 1, procedure);
    if (expression.kind == ADD || expression.kind == SUB || expression.kind == MUL ||
        expression.kind == DIVIDE || expression.kind == MOD || comparison(expression.kind))
    {
        if (const char* error = validateExpression(program, expression.left, depth + 1, procedure))
            return error;
        return validateExpression(program, expression.right, depth + 1, procedure);
    }
    return "unsupported expression kind";
}

const char* validate(const Program& program)
{
    if (program.variableCount < 0 || program.variableCount > CAPACITY ||
        program.constantCount < 0 || program.constantCount > CAPACITY ||
        program.statementCount < 0 || program.statementCount > CAPACITY ||
        program.expressionCount < 0 || program.expressionCount > EXPRESSION_CAPACITY)
        return "invalid AST size";

    for (int i = 0; i < program.variableCount; ++i)
    {
        const string& name = program.variables[i];
        if (name.empty() || findVariable(program, name) != i)
            return "empty or duplicate variable declaration";
    }

    for (int i = 0; i < program.constantCount; ++i)
    {
        const string& name = program.constants[i];
        if (name.empty() || findConstant(program, name) != i || findVariable(program, name) != -1)
            return "empty or duplicate constant declaration";
        if (program.values[i] < -32768 || program.values[i] > 32767)
            return "constant is outside the signed 16-bit range";
    }

    int procedure = -1;
    bool mainStarted = false;
    bool hasElse[CAPACITY]{};
    int depth = 0;
    for (int i = 0; i < program.statementCount; ++i)
    {
        const Statement& statement = program.statements[i];
        if (statement.kind == PROC_BEGIN)
        {
            if (mainStarted || procedure != -1)
                return "procedure must be declared before main";
            if (statement.target.empty() || findVariable(program, statement.target) != -1 ||
                findConstant(program, statement.target) != -1 || findProcedure(program, statement.target, i) != -1)
                return "empty or duplicate procedure name";
            const string& name = statement.pointer;
            if (!name.empty() && (findVariable(program, name) != -1 || findConstant(program, name) != -1 ||
                name == statement.target || findProcedure(program, name, i) != -1))
                return "duplicate pointer parameter";
            procedure = i;
            continue;
        }
        if (procedure == -1)
            mainStarted = true;
        if (statement.kind == PROC_END)
        {
            if (procedure == -1 || depth != 0)
                return "unexpected ENDPROC";
            procedure = -1;
        }
        else if (statement.kind == CALL)
        {
            int called = findProcedure(program, statement.target, i);
            if (called == -1)
                return "unknown procedure";
            if (procedure != -1 && statement.target == program.statements[procedure].target)
                return "recursive call is not supported";
            if (program.statements[called].pointer.empty() != statement.pointer.empty())
                return "wrong number of pointer arguments";
            if (!statement.pointer.empty() && findVariable(program, statement.pointer) == -1 &&
                !isPointer(program, procedure, statement.pointer))
                return "pointer argument must be a variable";
        }
        else if (statement.kind == ASSIGN || statement.kind == IF_BEGIN)
        {
            if (statement.kind == ASSIGN && findConstant(program, statement.target) != -1)
                return "cannot assign to a constant";
            if (statement.kind == ASSIGN && findVariable(program, statement.target) == -1 &&
                !isPointer(program, procedure, statement.target))
                return "missing or unknown assignment target";
            if (const char* error = validateExpression(program, statement.expression, 1, procedure))
                return error;
            if (statement.kind == IF_BEGIN)
            {
                if (!comparison(program.expressions[statement.expression].kind))
                    return "IF requires a comparison";
                hasElse[depth++] = false;
            }
        }
        else if (statement.kind == OTHERWISE)
        {
            if (!depth || hasElse[depth - 1])
                return "unexpected ELSE";
            hasElse[depth - 1] = true;
        }
        else if (statement.kind == IF_END)
        {
            if (!depth)
                return "unexpected ENDIF";
            --depth;
        }
        else
            return "unsupported statement kind";
    }
    if (depth) return "missing ENDIF";
    if (procedure != -1) return "missing ENDPROC";
    return nullptr;
}

int expressionStackSize(const Program& program, int index)
{
    const Expression& node = program.expressions[index];
    if (node.kind == NUMBER || node.kind == VARIABLE)
        return 0;

    int left = expressionStackSize(program, node.left);
    if (node.kind == POS || node.kind == NEG)
        return left;

    int right = WORD_SIZE + expressionStackSize(program, node.right);
    return left > right ? left : right;
}

int programStackSize(const Program& program)
{
    int procedureSizes[CAPACITY]{};
    int currentSize = 0;
    int procedure = -1;
    for (int i = 0; i < program.statementCount; ++i)
    {
        const Statement& statement = program.statements[i];
        if (statement.kind == PROC_BEGIN)
        {
            procedure = i;
            currentSize = 0;
        }
        else if (statement.kind == PROC_END)
        {
            procedureSizes[procedure] = currentSize;
            procedure = -1;
            currentSize = 0;
        }
        else if (statement.kind == CALL)
        {
            int called = findProcedure(program, statement.target, i);
            int size = WORD_SIZE + procedureSizes[called];
            if (!statement.pointer.empty() && !isPointer(program, procedure, statement.pointer))
                size += WORD_SIZE;
            if (size > currentSize)
                currentSize = size;
        }
        else if (statement.kind == ASSIGN || statement.kind == IF_BEGIN)
        {
            int size = expressionStackSize(program, statement.expression);
            if (size > currentSize)
                currentSize = size;
        }
    }
    return currentSize;
}

void emitOverflowCheck(ostream& out, int& checks)
{
    out << "    jno arith_ok_" << checks << '\n'
        << "    jmp near ptr cg_arithmetic_error\n"
        << "arith_ok_" << checks << ":\n";
    ++checks;
}

void emitExpression(ostream& out, const Program& program, int index, int procedure, bool& usesDivision, int& checks)
{
    const Expression& node = program.expressions[index];
    if (node.kind == NUMBER)
    {
        out << "    mov ax, " << node.number << '\n';
        return;
    }
    if (node.kind == VARIABLE)
    {
        int constant = findConstant(program, node.name);
        if (constant != -1)
            out << "    mov ax, " << program.values[constant] << '\n';
        else if (isPointer(program, procedure, node.name))
            out << "    mov ax, [si]\n";
        else
            out << "    mov ax, v_" << findVariable(program, node.name) << '\n';
        return;
    }

    emitExpression(out, program, node.left, procedure, usesDivision, checks);
    if (node.kind == POS || node.kind == NEG)
    {
        if (node.kind == NEG)
        {
            out << "    neg ax\n";
            emitOverflowCheck(out, checks);
        }
        return;
    }

    out << "    push ax\n";
    emitExpression(out, program, node.right, procedure, usesDivision, checks);
    out << "    mov bx, ax\n"
           "    pop ax\n";
    if (node.kind == ADD)
        out << "    add ax, bx\n";
    else if (node.kind == SUB)
        out << "    sub ax, bx\n";
    else if (node.kind == MUL)
        out << "    imul bx\n";
    else if (comparison(node.kind))
    {
        static const char* jumps[] = { "je", "jne", "jl", "jle", "jg", "jge" };
        out << "    cmp ax, bx\n"
               "    mov ax, 1\n    " << jumps[node.kind - EQ] << " cmp_done_" << index << '\n'
            << "    dec ax\ncmp_done_" << index << ":\n";
    }
    else
    {
        usesDivision = true;
        out << "    call cg_divide\n";
        if (node.kind == MOD)
            out << "    mov ax, dx\n";
    }
    if (node.kind == ADD || node.kind == SUB || node.kind == MUL)
        emitOverflowCheck(out, checks);
}

bool generate(const Program& program, const char* path)
{
    if (const char* error = validate(program))
    {
        cerr << "Error: " << error << '\n';
        return false;
    }
    if (programStackSize(program) > STACK_SIZE - STACK_RESERVE)
    {
        cerr << "Error: program needs too much stack space\n";
        return false;
    }

    ofstream out(path);
    if (!out)
    {
        cerr << "Error: cannot open output file: " << path << '\n';
        return false;
    }

    out << ".8086\n"
           ".MODEL SMALL\n"
        << ".STACK " << STACK_SIZE << "\n\n"
        << ".DATA\n"
           "    cg_dummy DB 0\n";

    for (int i = 0; i < program.variableCount; ++i)
        out << "    v_" << i << " DW ?\n";

    out << "\n.CODE\n";
    bool usesDivision = false;
    int overflowChecks = 0;
    int procedure = -1;
    int labels[CAPACITY]{};
    int depth = 0;
    bool mainStarted = false;
    for (int i = 0; i <= program.statementCount; ++i)
    {
        if (!mainStarted && procedure == -1 &&
            (i == program.statementCount || program.statements[i].kind != PROC_BEGIN))
        {
            out << "main PROC\n    mov ax, @data\n    mov ds, ax\n\n";
            mainStarted = true;
        }
        if (i == program.statementCount) break;
        const Statement& statement = program.statements[i];
        if (statement.kind == PROC_BEGIN)
        {
            procedure = i;
            out << "p_" << i << " PROC NEAR\n";
        }
        else if (statement.kind == PROC_END)
        {
            out << "    ret\np_" << procedure << " ENDP\n\n";
            procedure = -1;
        }
        else if (statement.kind == CALL)
        {
            bool changePointer = !statement.pointer.empty() && !isPointer(program, procedure, statement.pointer);
            if (changePointer)
                out << "    push si\n    mov si, OFFSET v_" << findVariable(program, statement.pointer) << '\n';
            out << "    call p_" << findProcedure(program, statement.target, i) << '\n';
            if (changePointer)
                out << "    pop si\n";
        }
        else if (statement.kind == ASSIGN)
        {
            emitExpression(out, program, statement.expression, procedure, usesDivision, overflowChecks);
            if (isPointer(program, procedure, statement.target))
                out << "    mov [si], ax\n\n";
            else
                out << "    mov v_" << findVariable(program, statement.target) << ", ax\n\n";
        }
        else if (statement.kind == IF_BEGIN)
        {
            emitExpression(out, program, statement.expression, procedure, usesDivision, overflowChecks);
            out << "    or ax, ax\n    jnz then_" << i << "\n    jmp next_" << i
                << "\nthen_" << i << ":\n";
            labels[depth++] = i;
        }
        else if (statement.kind == OTHERWISE)
        {
            out << "    jmp next_" << i << "\nnext_" << labels[depth - 1] << ":\n";
            labels[depth - 1] = i;
        }
        else if (statement.kind == IF_END)
        {
            out << "next_" << labels[--depth] << ":\n";
        }
    }

    out << "    mov ax, 4C00h\n"
           "    int 21h\n"
           "main ENDP\n";
    if (usesDivision)
        out << "\ncg_divide PROC NEAR\n"
               "    or bx, bx\n"
               "    jz cg_div_error\n"
               "    cmp ax, 8000h\n"
               "    jne cg_div_ok\n"
               "    cmp bx, -1\n"
               "    je cg_div_error\n"
               "cg_div_ok:\n"
               "    cwd\n"
               "    idiv bx\n"
               "    ret\n"
               "cg_div_error:\n"
               "    mov ax, 4C02h\n"
               "    int 21h\n"
               "cg_divide ENDP\n";
    if (overflowChecks > 0)
        out << "\ncg_arithmetic_error:\n"
               "    mov ax, 4C03h\n"
               "    int 21h\n";
    out << "END main\n";

    out.close();
    if (!out)
    {
        cerr << "Error: cannot write output file: " << path << '\n';
        return false;
    }
    return true;
}
