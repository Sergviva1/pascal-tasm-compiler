#include <fstream>
#include <iostream>
#include <string>
#include "ast_loader.h"

using namespace std;
using namespace pascal::parser;

// Numbered records preserve the exact indices and fields produced by parse().
bool loadAST(const char* path, Result& result)
{
    ifstream input(path);
    Result data{};
    string command, extra;
    if (!(input >> command) || command != "AST2" ||
        !(input >> data.symbols.count >> data.program.expressionCount >>
          data.program.statementCount >> data.program.first) ||
        data.symbols.count < 0 || data.symbols.count > MAX_SYMBOLS ||
        data.program.expressionCount < 0 || data.program.expressionCount > MAX_EXPRESSIONS ||
        data.program.statementCount < 0 || data.program.statementCount > MAX_STATEMENTS)
    {
        cerr << "Error: invalid AST header: " << path << '\n';
        return false;
    }

    for (int i = 0; i < data.symbols.count; ++i)
    {
        Symbol& node = data.symbols.entries[i];
        int index, kind, type;
        if (!(input >> command >> index >> node.name >> kind >> type >> node.scope >>
              node.value >> node.parameterCount >> node.body >> node.line >> node.column) ||
            command != "S" || index != i || kind < 0 || kind > 3 || type < 0 || type > 3)
            return false;
        node.kind = static_cast<SymbolKind>(kind);
        node.type = static_cast<ValueType>(type);
    }

    for (int i = 0; i < data.program.expressionCount; ++i)
    {
        Expression& node = data.program.expressions[i];
        int index, kind, type, operation;
        if (!(input >> command >> index >> kind >> type >> node.value >> node.symbol >>
              operation >> node.left >> node.right >> node.nextArgument) ||
            command != "E" || index != i || kind < 0 || kind > 7 ||
            type < 0 || type > 3 || operation < 0 || operation > 15)
            return false;
        node.kind = static_cast<ExpressionKind>(kind);
        node.type = static_cast<ValueType>(type);
        node.operation = static_cast<Operation>(operation);
    }

    for (int i = 0; i < data.program.statementCount; ++i)
    {
        Statement& node = data.program.statements[i];
        int index, kind, indirect;
        if (!(input >> command >> index >> kind >> node.target >> indirect >>
              node.expression >> node.first >> node.alternative >> node.next) ||
            command != "T" || index != i || kind < 0 || kind > 3 || indirect < 0 || indirect > 1)
            return false;
        node.kind = static_cast<StatementKind>(kind);
        node.indirect = indirect != 0;
    }
    if (input >> extra || input.bad())
        return false;
    result = data;
    return true;
}

bool saveAST(const char* path, const Result& result)
{
    ofstream out(path);
    if (!out || result.symbols.count < 0 || result.symbols.count > MAX_SYMBOLS ||
        result.program.expressionCount < 0 || result.program.expressionCount > MAX_EXPRESSIONS ||
        result.program.statementCount < 0 || result.program.statementCount > MAX_STATEMENTS)
        return false;
    const Program& p = result.program;
    out << "AST2 " << result.symbols.count << ' ' << p.expressionCount << ' '
        << p.statementCount << ' ' << p.first << '\n';
    for (int i = 0; i < result.symbols.count; ++i)
    {
        const Symbol& s = result.symbols.entries[i];
        out << "S " << i << ' ' << s.name << ' ' << int(s.kind) << ' ' << int(s.type)
            << ' ' << s.scope << ' ' << s.value << ' ' << s.parameterCount << ' '
            << s.body << ' ' << s.line << ' ' << s.column << '\n';
    }
    for (int i = 0; i < p.expressionCount; ++i)
    {
        const Expression& e = p.expressions[i];
        out << "E " << i << ' ' << int(e.kind) << ' ' << int(e.type) << ' ' << e.value
            << ' ' << e.symbol << ' ' << int(e.operation) << ' ' << e.left << ' '
            << e.right << ' ' << e.nextArgument << '\n';
    }
    for (int i = 0; i < p.statementCount; ++i)
    {
        const Statement& s = p.statements[i];
        out << "T " << i << ' ' << int(s.kind) << ' ' << s.target << ' ' << int(s.indirect)
            << ' ' << s.expression << ' ' << s.first << ' ' << s.alternative << ' ' << s.next << '\n';
    }
    out.close();
    return bool(out);
}
