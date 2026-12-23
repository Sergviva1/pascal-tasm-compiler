#include <fstream>
#include <iostream>
#include <string>
#include "ast.h"

using namespace std;
using namespace pascal::parser;

const int STACK_SIZE = 4096;
const int STACK_RESERVE = 128;
const int WORD_SIZE = 2;

bool symbolIndex(const Result& result, int index)
{
    return index >= 0 && index < result.symbols.count;
}

bool expressionIndex(const Result& result, int index)
{
    return index >= 0 && index < result.program.expressionCount;
}

bool statementIndex(const Result& result, int index)
{
    return index >= 0 && index < result.program.statementCount;
}

bool valueType(ValueType type)
{
    return type == ValueType::Integer || type == ValueType::Boolean ||
           type == ValueType::IntegerPointer;
}

int valueSize(ValueType type)
{
    return type == ValueType::IntegerPointer ? 4 : WORD_SIZE;
}

bool visible(const Result& result, int owner, int procedure)
{
    if (owner == GLOBAL_SCOPE)
        return true;
    for (int i = 0; i < MAX_SYMBOLS && procedure != GLOBAL_SCOPE; ++i)
    {
        if (owner == procedure)
            return true;
        if (!symbolIndex(result, procedure))
            return false;
        procedure = result.symbols.entries[procedure].scope;
    }
    return false;
}

bool literalValid(ValueType type, int number)
{
    if (type == ValueType::Integer)
        return number >= -32768 && number <= 32767;
    return type == ValueType::Boolean && (number == 0 || number == 1);
}

bool comparison(Operation operation)
{
    return operation >= Operation::Equal && operation <= Operation::GreaterEqual;
}

const char* validateExpression(const Result& result, int index, int procedure, int depth)
{
    if (!expressionIndex(result, index))
        return "missing or invalid expression operand";
    if (depth > MAX_EXPRESSIONS)
        return "expression depth limit exceeded or cyclic AST";
    const Expression& node = result.program.expressions[index];
    if (!valueType(node.type))
        return "invalid expression type";

    if (node.kind == ExpressionKind::IntegerLiteral || node.kind == ExpressionKind::BooleanLiteral)
    {
        ValueType type = node.kind == ExpressionKind::IntegerLiteral ?
                         ValueType::Integer : ValueType::Boolean;
        if (node.type != type || !literalValid(type, node.value))
            return "invalid literal";
        return nullptr;
    }
    if (node.kind == ExpressionKind::Variable || node.kind == ExpressionKind::Constant ||
        node.kind == ExpressionKind::Address || node.kind == ExpressionKind::Dereference)
    {
        if (!symbolIndex(result, node.symbol))
            return "unknown symbol";
        const Symbol& symbol = result.symbols.entries[node.symbol];
        if (!visible(result, symbol.scope, procedure))
            return "symbol is outside its scope";
        bool variable = symbol.kind == SymbolKind::Variable || symbol.kind == SymbolKind::Parameter;
        if (node.kind == ExpressionKind::Constant)
            return symbol.kind == SymbolKind::Constant && node.type == symbol.type ?
                   nullptr : "invalid constant expression";
        if (!variable)
            return "expression requires a variable";
        if (node.kind == ExpressionKind::Address)
            return symbol.type == ValueType::Integer && node.type == ValueType::IntegerPointer ?
                   nullptr : "invalid address expression";
        if (node.kind == ExpressionKind::Dereference)
            return symbol.type == ValueType::IntegerPointer && node.type == ValueType::Integer ?
                   nullptr : "invalid dereference expression";
        return node.type == symbol.type ? nullptr : "variable type mismatch";
    }
    if (node.kind != ExpressionKind::Unary && node.kind != ExpressionKind::Binary)
        return "unknown expression kind";

    // Parser creates children before their parent. This also excludes cycles and
    // malformed forward references. Limit depth independently of storage size.
    if (node.left < 0 || node.left >= index)
        return "invalid left operand index";
    if (const char* error = validateExpression(result, node.left, procedure, depth + 1))
        return error;
    ValueType left = result.program.expressions[node.left].type;
    if (node.kind == ExpressionKind::Unary)
    {
        if (node.operation == Operation::Not)
            return left == ValueType::Boolean && node.type == ValueType::Boolean ?
                   nullptr : "invalid boolean operand";
        if (node.operation == Operation::Positive || node.operation == Operation::Negative)
            return left == ValueType::Integer && node.type == ValueType::Integer ?
                   nullptr : "invalid integer operand";
        return "unknown unary operation";
    }
    if (node.right < 0 || node.right >= index)
        return "invalid right operand index";
    if (const char* error = validateExpression(result, node.right, procedure, depth + 1))
        return error;
    ValueType right = result.program.expressions[node.right].type;
    if (node.operation == Operation::And || node.operation == Operation::Or)
        return left == ValueType::Boolean && right == left && node.type == left ?
               nullptr : "invalid boolean operands";
    if (comparison(node.operation))
        return left == ValueType::Integer && right == left && node.type == ValueType::Boolean ?
               nullptr : "invalid comparison operands";
    if (node.operation >= Operation::Add && node.operation <= Operation::Divide)
        return left == ValueType::Integer && right == left && node.type == left ?
               nullptr : "invalid arithmetic operands";
    return "unknown binary operation";
}

const char* validateStatements(const Result& result, int index, int procedure, bool visited[])
{
    while (index != NO_STATEMENT)
    {
        if (!statementIndex(result, index) || visited[index])
            return "invalid or cyclic statement link";
        visited[index] = true;
        const Statement& node = result.program.statements[index];

        if (node.kind == StatementKind::Assignment)
        {
            if (!symbolIndex(result, node.target))
                return "unknown assignment target";
            const Symbol& target = result.symbols.entries[node.target];
            if (target.kind == SymbolKind::Constant)
                return "cannot assign to a constant";
            if ((target.kind != SymbolKind::Variable && target.kind != SymbolKind::Parameter) ||
                !visible(result, target.scope, procedure))
                return "invalid assignment target";
            if (const char* error = validateExpression(result, node.expression, procedure, 1))
                return error;
            if (node.indirect && target.type != ValueType::IntegerPointer)
                return "invalid indirect assignment";
            ValueType type = node.indirect ? ValueType::Integer : target.type;
            if (type != result.program.expressions[node.expression].type)
                return "assignment type mismatch";
        }
        else if (node.kind == StatementKind::Call)
        {
            if (!symbolIndex(result, node.target))
                return "unknown procedure";
            const Symbol& target = result.symbols.entries[node.target];
            if (target.kind != SymbolKind::Procedure || !visible(result, target.scope, procedure))
                return "unknown procedure";
            int argument = node.expression;
            for (int i = 0; i < target.parameterCount; ++i)
            {
                if (argument == NO_EXPRESSION)
                    return "wrong number of arguments";
                if (const char* error = validateExpression(result, argument, procedure, 1))
                    return error;
                const Expression& expression = result.program.expressions[argument];
                const Symbol& parameter = result.symbols.entries[node.target + 1 + i];
                if (expression.type != parameter.type)
                    return "argument type mismatch";
                argument = expression.nextArgument;
            }
            if (argument != NO_EXPRESSION)
                return "wrong number of arguments";
        }
        else if (node.kind == StatementKind::Block)
        {
            if (const char* error = validateStatements(result, node.first, procedure, visited))
                return error;
        }
        else if (node.kind == StatementKind::If)
        {
            if (const char* error = validateExpression(result, node.expression, procedure, 1))
                return error;
            if (result.program.expressions[node.expression].type != ValueType::Boolean)
                return "IF requires boolean condition";
            if (node.first == NO_STATEMENT)
                return "missing THEN statement";
            if (const char* error = validateStatements(result, node.first, procedure, visited))
                return error;
            if (const char* error = validateStatements(result, node.alternative, procedure, visited))
                return error;
        }
        else return "unknown statement kind";
        index = node.next;
    }
    return nullptr;
}

const char* validate(const Result& result)
{
    const SymbolTable& symbols = result.symbols;
    const Program& p = result.program;
    if (symbols.count < 0 || symbols.count > MAX_SYMBOLS ||
        p.expressionCount < 0 || p.expressionCount > MAX_EXPRESSIONS ||
        p.statementCount < 0 || p.statementCount > MAX_STATEMENTS)
        return "invalid AST size";

    for (int i = 0; i < symbols.count; ++i)
    {
        const Symbol& s = symbols.entries[i];
        if (s.name.empty() || (s.scope != GLOBAL_SCOPE &&
            (s.scope < 0 || s.scope >= i || symbols.entries[s.scope].kind != SymbolKind::Procedure)))
            return "invalid symbol scope";
        for (int j = 0; j < i; ++j)
            if (symbols.entries[j].scope == s.scope && symbols.entries[j].name == s.name)
                return "duplicate symbol";
        if (s.kind == SymbolKind::Procedure)
        {
            if (s.type != ValueType::NoValue || s.parameterCount < 0 ||
                s.parameterCount > symbols.count - i - 1)
                return "invalid procedure declaration";
            for (int j = 1; j <= s.parameterCount; ++j)
                if (symbols.entries[i + j].kind != SymbolKind::Parameter ||
                    symbols.entries[i + j].scope != i)
                    return "invalid parameter declaration";
        }
        else if (!valueType(s.type))
            return "invalid symbol type";
        else if (s.kind == SymbolKind::Constant)
        {
            if (!literalValid(s.type, s.value))
                return "invalid constant";
        }
        else if (s.kind == SymbolKind::Parameter)
        {
            if (s.scope == GLOBAL_SCOPE || i > s.scope + symbols.entries[s.scope].parameterCount)
                return "invalid parameter scope";
        }
        else if (s.kind != SymbolKind::Variable)
            return "unknown symbol kind";
    }
    bool visited[MAX_STATEMENTS]{};
    for (int i = 0; i < symbols.count; ++i)
        if (symbols.entries[i].kind == SymbolKind::Procedure)
            if (const char* error = validateStatements(result, symbols.entries[i].body, i, visited))
                return error;
    if (const char* error = validateStatements(result, p.first, GLOBAL_SCOPE, visited))
        return error;
    for (int i = 0; i < p.statementCount; ++i)
        if (!visited[i])
            return "unreachable statement";
    return nullptr;
}

// BP frame: saved BP, return IP, static link, arguments. Local variables
// occupy negative offsets. Pointer values carry offset and segment.
struct Layout
{
    int offsets[MAX_SYMBOLS]{};
    int localBytes[MAX_SYMBOLS]{};
    int argumentBytes[MAX_SYMBOLS]{};
};

void buildLayout(const Result& result, Layout& layout)
{
    for (int i = 0; i < result.symbols.count; ++i)
    {
        const Symbol& s = result.symbols.entries[i];
        if (s.kind == SymbolKind::Procedure)
        {
            for (int j = 1; j <= s.parameterCount; ++j)
                layout.argumentBytes[i] += valueSize(result.symbols.entries[i + j].type);
            int offset = 6 + layout.argumentBytes[i];
            for (int j = 1; j <= s.parameterCount; ++j)
            {
                offset -= valueSize(result.symbols.entries[i + j].type);
                layout.offsets[i + j] = offset;
            }
        }
        else if (s.kind == SymbolKind::Variable && s.scope != GLOBAL_SCOPE)
        {
            layout.localBytes[s.scope] += valueSize(s.type);
            layout.offsets[i] = -layout.localBytes[s.scope];
        }
    }
}

string offsetText(int offset)
{
    return offset >= 0 ? "+" + to_string(offset) : to_string(offset);
}

void emitFrame(ostream& out, const Result& result, int procedure, int owner)
{
    out << "    mov si, bp\n";
    while (procedure != owner)
    {
        out << "    mov si, word ptr ss:[si+4]\n";
        procedure = result.symbols.entries[procedure].scope;
    }
}

string emitLocation(ostream& out, const Result& result, const Layout& layout,
                    int procedure, int symbol, int extra = 0)
{
    if (result.symbols.entries[symbol].scope == GLOBAL_SCOPE)
        return "v_" + to_string(symbol) + (extra ? offsetText(extra) : "");
    emitFrame(out, result, procedure, result.symbols.entries[symbol].scope);
    return "ss:[si" + offsetText(layout.offsets[symbol] + extra) + "]";
}

void emitGuard(ostream& out, int bytes, int& labels)
{
    int id = labels++;
    out << "    mov cx, sp\n    sub cx, " << bytes << "\n    jnc stack_cmp_" << id
        << "\n    jmp near ptr cg_stack_error\nstack_cmp_" << id
        << ":\n    cmp cx, cg_stack_limit\n    jae stack_ok_" << id
        << "\n    jmp near ptr cg_stack_error\nstack_ok_" << id << ":\n";
}

void emitOverflowCheck(ostream& out, int& labels)
{
    int id = labels++;
    out << "    jno arith_ok_" << id << "\n    jmp near ptr cg_arithmetic_error\narith_ok_" << id << ":\n";
}

void emitPointerCheck(ostream& out, int& labels)
{
    int id = labels++;
    out << "    or dx, dx\n    jnz ptr_ok_" << id
        << "\n    jmp near ptr cg_pointer_error\nptr_ok_" << id << ":\n";
}

void emitExpression(ostream& out, const Result& result, const Layout& layout,
                    int index, int procedure, int& labels)
{
    const Expression& node = result.program.expressions[index];
    if (node.kind == ExpressionKind::IntegerLiteral || node.kind == ExpressionKind::BooleanLiteral)
    {
        out << "    mov ax, " << node.value << '\n';
        return;
    }
    if (node.kind == ExpressionKind::Constant)
    {
        out << "    mov ax, " << result.symbols.entries[node.symbol].value << '\n';
        return;
    }
    if (node.kind == ExpressionKind::Address)
    {
        const Symbol& symbol = result.symbols.entries[node.symbol];
        if (symbol.scope == GLOBAL_SCOPE)
            out << "    mov ax, OFFSET v_" << node.symbol << "\n    mov dx, ds\n";
        else
        {
            emitFrame(out, result, procedure, symbol.scope);
            out << "    lea ax, [si" << offsetText(layout.offsets[node.symbol]) << "]\n    mov dx, ss\n";
        }
        return;
    }
    if (node.kind == ExpressionKind::Variable || node.kind == ExpressionKind::Dereference)
    {
        string low = emitLocation(out, result, layout, procedure, node.symbol);
        out << "    mov ax, word ptr " << low << '\n';
        if (result.symbols.entries[node.symbol].type == ValueType::IntegerPointer)
        {
            string high = emitLocation(out, result, layout, procedure, node.symbol, 2);
            out << "    mov dx, word ptr " << high << '\n';
        }
        if (node.kind == ExpressionKind::Dereference)
        {
            emitPointerCheck(out, labels);
            out << "    mov es, dx\n    mov bx, ax\n    mov ax, word ptr es:[bx]\n";
        }
        return;
    }
    emitExpression(out, result, layout, node.left, procedure, labels);
    if (node.kind == ExpressionKind::Unary)
    {
        if (node.operation == Operation::Negative)
        {
            out << "    neg ax\n";
            emitOverflowCheck(out, labels);
        }
        else if (node.operation == Operation::Not)
            out << "    xor ax, 1\n";
        return;
    }
    emitGuard(out, WORD_SIZE, labels);
    out << "    push ax\n";
    emitExpression(out, result, layout, node.right, procedure, labels);
    out << "    mov bx, ax\n    pop ax\n";
    if (node.operation == Operation::Add || node.operation == Operation::Subtract ||
        node.operation == Operation::Multiply)
    {
        if (node.operation == Operation::Add) out << "    add ax, bx\n";
        if (node.operation == Operation::Subtract) out << "    sub ax, bx\n";
        if (node.operation == Operation::Multiply) out << "    imul bx\n";
        emitOverflowCheck(out, labels);
    }
    else if (node.operation == Operation::Divide)
    {
        emitGuard(out, WORD_SIZE, labels);
        out << "    call cg_divide\n";
    }
    else if (node.operation == Operation::And) out << "    and ax, bx\n";
    else if (node.operation == Operation::Or) out << "    or ax, bx\n";
    else
    {
        const char* jumps[] = {"je", "jne", "jl", "jle", "jg", "jge"};
        int id = labels++;
        out << "    cmp ax, bx\n    mov ax, 1\n    "
            << jumps[int(node.operation) - int(Operation::Equal)] << " cmp_done_" << id
            << "\n    dec ax\ncmp_done_" << id << ":\n";
    }
}

void emitStatements(ostream& out, const Result& result, const Layout& layout,
                    int index, int procedure, int& labels)
{
    while (index != NO_STATEMENT)
    {
        const Statement& node = result.program.statements[index];
        if (node.kind == StatementKind::Assignment)
        {
            emitExpression(out, result, layout, node.expression, procedure, labels);
            const Symbol& target = result.symbols.entries[node.target];
            string low = emitLocation(out, result, layout, procedure, node.target);
            if (node.indirect)
            {
                out << "    mov bx, word ptr " << low << '\n';
                string high = emitLocation(out, result, layout, procedure, node.target, 2);
                out << "    mov dx, word ptr " << high << '\n';
                emitPointerCheck(out, labels);
                out << "    mov es, dx\n    mov word ptr es:[bx], ax\n";
            }
            else
            {
                out << "    mov word ptr " << low << ", ax\n";
                if (target.type == ValueType::IntegerPointer)
                {
                    string high = emitLocation(out, result, layout, procedure, node.target, 2);
                    out << "    mov word ptr " << high << ", dx\n";
                }
            }
        }
        else if (node.kind == StatementKind::Call)
        {
            int argument = node.expression;
            while (argument != NO_EXPRESSION)
            {
                emitExpression(out, result, layout, argument, procedure, labels);
                int bytes = valueSize(result.program.expressions[argument].type);
                emitGuard(out, bytes, labels);
                if (bytes == 4) out << "    push dx\n";
                out << "    push ax\n";
                argument = result.program.expressions[argument].nextArgument;
            }
            emitGuard(out, 2 * WORD_SIZE, labels);
            int owner = result.symbols.entries[node.target].scope;
            if (owner == GLOBAL_SCOPE)
                out << "    xor si, si\n";
            else
                emitFrame(out, result, procedure, owner);
            out << "    push si\n    call p_" << node.target << "\n    add sp, "
                << layout.argumentBytes[node.target] + WORD_SIZE << '\n';
        }
        else if (node.kind == StatementKind::Block)
            emitStatements(out, result, layout, node.first, procedure, labels);
        else if (node.kind == StatementKind::If)
        {
            int id = labels++;
            emitExpression(out, result, layout, node.expression, procedure, labels);
            out << "    or ax, ax\n    jnz then_" << id
                << "\n    jmp near ptr next_" << id << "\nthen_" << id << ":\n";
            emitStatements(out, result, layout, node.first, procedure, labels);
            if (node.alternative != NO_STATEMENT)
            {
                out << "    jmp near ptr end_" << id << "\nnext_" << id << ":\n";
                emitStatements(out, result, layout, node.alternative, procedure, labels);
                out << "end_" << id << ":\n";
            }
            else out << "next_" << id << ":\n";
        }
        index = node.next;
    }
}

bool generate(const Result& result, const char* path)
{
    if (const char* error = validate(result))
    {
        cerr << "Error: " << error << '\n';
        return false;
    }
    Layout layout;
    buildLayout(result, layout);
    ofstream out(path);
    if (!out)
    {
        cerr << "Error: cannot open output file: " << path << '\n';
        return false;
    }
    out << ".8086\n.MODEL SMALL\n.STACK " << STACK_SIZE << "\n\n.DATA\n";
    // First words of .DATA belong to global variables, identified by symbol index.
    for (int i = 0; i < result.symbols.count; ++i)
    {
        const Symbol& symbol = result.symbols.entries[i];
        if (symbol.kind == SymbolKind::Variable && symbol.scope == GLOBAL_SCOPE)
            out << "    v_" << i << " DW " << (symbol.type == ValueType::IntegerPointer ? "0, 0" : "0") << '\n';
    }
    out << "    cg_stack_limit DW 0\n\n.CODE\n";
    int labels = 0;
    for (int i = 0; i < result.symbols.count; ++i)
    {
        const Symbol& symbol = result.symbols.entries[i];
        if (symbol.kind != SymbolKind::Procedure) continue;
        out << "p_" << i << " PROC NEAR\n";
        emitGuard(out, WORD_SIZE + layout.localBytes[i], labels);
        out << "    push bp\n    mov bp, sp\n";
        if (layout.localBytes[i])
        {
            out << "    sub sp, " << layout.localBytes[i] << "\n    xor ax, ax\n";
            for (int j = WORD_SIZE; j <= layout.localBytes[i]; j += WORD_SIZE)
                out << "    mov word ptr [bp-" << j << "], ax\n";
        }
        emitStatements(out, result, layout, symbol.body, i, labels);
        out << "    mov sp, bp\n    pop bp\n    ret\np_" << i << " ENDP\n\n";
    }
    out << "main PROC\n    mov ax, @data\n    mov ds, ax\n"
        << "    mov ax, sp\n    sub ax, " << STACK_SIZE - STACK_RESERVE
        << "\n    mov cg_stack_limit, ax\n    xor bp, bp\n";
    emitStatements(out, result, layout, result.program.first, GLOBAL_SCOPE, labels);
    out << "    mov ax, 4C00h\n    int 21h\nmain ENDP\n\n"
        << "cg_divide PROC NEAR\n    or bx, bx\n    jz cg_div_error\n"
           "    cmp ax, 8000h\n    jne cg_div_ok\n    cmp bx, -1\n    je cg_div_error\n"
           "cg_div_ok:\n    cwd\n    idiv bx\n    ret\ncg_divide ENDP\n"
           "cg_div_error:\n    mov ax, 4C02h\n    int 21h\n"
           "cg_arithmetic_error:\n    mov ax, 4C03h\n    int 21h\n"
           "cg_stack_error:\n    mov ax, 4C04h\n    int 21h\n"
           "cg_pointer_error:\n    mov ax, 4C05h\n    int 21h\nEND main\n";
    out.close();
    if (!out)
    {
        cerr << "Error: cannot write output file: " << path << '\n';
        return false;
    }
    return true;
}
