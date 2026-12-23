#include "parser.hpp"
#include <ostream>
#include <utility>

namespace pascal::parser {

namespace {

char lowerAscii(char c) {
    if (c >= 'A' && c <= 'Z') {
        c = static_cast<char>(c - 'A' + 'a');
    }
    return c;
}

std::string normalize(std::string name) {
    for (char& c : name) {
        c = lowerAscii(c);
    }
    return name;
}

const char* typeName(ValueType type) {
    switch (type) {
        case ValueType::Integer: return "integer";
        case ValueType::Boolean: return "boolean";
        case ValueType::IntegerPointer: return "^integer";
        case ValueType::NoValue: return "—";
    }
    return "";
}

const char* operationName(Operation operation) {
    switch (operation) {
        case Operation::Positive:
        case Operation::Add: return "+";
        case Operation::Negative:
        case Operation::Subtract: return "-";
        case Operation::Multiply: return "*";
        case Operation::Divide: return "div";
        case Operation::Not: return "not";
        case Operation::And: return "and";
        case Operation::Or: return "or";
        case Operation::Equal: return "=";
        case Operation::NotEqual: return "<>";
        case Operation::Less: return "<";
        case Operation::LessEqual: return "<=";
        case Operation::Greater: return ">";
        case Operation::GreaterEqual: return ">=";
        case Operation::None: return "";
    }
    return "";
}

class Parser {
private:
    const TokenStorage& tokens;
    Result& result;
    Diagnostic& diagnostic;
    std::size_t position = 0;
    int assignmentCount = 0;
    int scope = GLOBAL_SCOPE;

    const Token* currentToken() const {
        if (position >= tokens.size()) return nullptr;
        return &tokens[position];
    }

    bool isIntegerLiteral() const {
        return isCurrentToken(TokenType::DECIMAL_INTEGER) || isCurrentToken(TokenType::HEX_INTEGER);
    }

    bool isCurrentToken(TokenType type) const {
        const Token* token = currentToken();
        if (token == nullptr || token->type != type) return false;
        if (type == TokenType::IDENTIFIER) {
            const std::string name = normalize(token->lexeme);
            if (name == "div" || name == "true" || name == "false") return false;
        }
        return true;
    }

    bool readRequiredToken(TokenType type, const char* description) {
        if (!isCurrentToken(type)) {
            reportUnexpectedToken(description);
            return false;
        }
        ++position;
        return true;
    }

    void reportError(const Token& token, std::string message) {
        diagnostic = {token.line, token.column, std::move(message)};
    }

    void reportUnexpectedToken(const char* description) {
        const std::string prefix = std::string("ожидалось ") + description;
        const Token* token = currentToken();
        if (token != nullptr) {
            if (token->type == TokenType::END_OF_FILE) {
                reportError(*token, prefix + ", получен конец ввода");
            } else {
                reportError(*token, prefix + ", получено '" + token->lexeme + "'");
            }
            return;
        }

        const std::string message = prefix + ", поток токенов исчерпан без END_OF_FILE";
        if (position > 0) {
            reportError(tokens[position - 1], message);
        } else {
            diagnostic = {1, 1, message};
        }
    }

    int findSymbol(const std::string& name, int owner) const {
        const SymbolTable& table = result.symbols;
        for (int i = table.count - 1; i > owner; --i) {
            if (table.entries[i].scope == owner && table.entries[i].name == name) return i;
        }
        return -1;
    }

    int resolveSymbol(const Token& token) {
        const std::string name = normalize(token.lexeme);
        int owner = scope;
        while (true) {
            const int index = findSymbol(name, owner);
            if (index >= 0) return index;
            if (owner == GLOBAL_SCOPE) break;
            owner = result.symbols.entries[owner].scope;
        }
        reportError(token, "имя '" + token.lexeme + "' не объявлено");
        return -1;
    }

    bool addSymbol(const Token& token, SymbolKind kind) {
        std::string name = normalize(token.lexeme);
        SymbolTable& table = result.symbols;
        const int index = findSymbol(name, scope);
        if (index >= 0) {
            const Symbol& previous = table.entries[index];
            reportError(token, "повторное объявление '" + token.lexeme +
                               "' (первое объявление: " + std::to_string(previous.line) + ":" +
                               std::to_string(previous.column) + ")");
            return false;
        }
        if (table.count >= MAX_SYMBOLS) {
            const bool variablesOnly = kind == SymbolKind::Variable && scope == GLOBAL_SCOPE &&
                                       table.entries[0].kind == SymbolKind::Variable;
            const char* limit = variablesOnly ? "превышен лимит объявленных переменных: " : "превышен лимит объявлений: ";
            reportError(token, limit + std::to_string(MAX_SYMBOLS));
            return false;
        }
        table.entries[table.count] = {std::move(name), ValueType::Integer, token.line, token.column, kind, scope};
        ++table.count;
        return true;
    }

    bool readConstant() {
        const Token* name = currentToken();
        if (!readRequiredToken(TokenType::IDENTIFIER, "имя константы")) return false;
        if (!addSymbol(*name, SymbolKind::Constant)) return false;
        if (!readRequiredToken(TokenType::EQUAL, "'='")) return false;

        Symbol& symbol = result.symbols.entries[result.symbols.count - 1];
        const Token* token = currentToken();
        if (token && token->type == TokenType::IDENTIFIER &&
            (normalize(token->lexeme) == "true" || normalize(token->lexeme) == "false")) {
            symbol.type = ValueType::Boolean;
            symbol.value = normalize(token->lexeme) == "true";
            ++position;
        } else {
            const Token* minus = nullptr;
            if (isCurrentToken(TokenType::MINUS)) {
                minus = token;
                ++position;
            } else if (isCurrentToken(TokenType::PLUS)) {
                ++position;
            }
            const Token* literal = currentToken();
            if (!isIntegerLiteral()) {
                reportUnexpectedToken("целочисленный литерал");
                return false;
            }
            ++position;
            const int magnitude = integerMagnitude(*literal, minus);
            if (magnitude < 0) return false;
            symbol.value = minus ? -magnitude : magnitude;
        }
        return readRequiredToken(TokenType::SEMICOLON, "';'");
    }

    bool readDeclaration(SymbolKind kind) {
        const int firstName = result.symbols.count;
        while (true) {
            const Token* name = currentToken();
            const char* description = kind == SymbolKind::Parameter ? "имя параметра" : "имя переменной";
            if (!readRequiredToken(TokenType::IDENTIFIER, description)) return false;
            if (!addSymbol(*name, kind)) return false;

            if (!isCurrentToken(TokenType::COMMA)) break;
            ++position;
        }

        if (!readRequiredToken(TokenType::COLON, "':'")) return false;
        ValueType type;
        if (isCurrentToken(TokenType::CARET)) {
            ++position;
            if (!isCurrentToken(TokenType::INTEGER_TYPE)) {
                reportUnexpectedToken("'integer' после '^'");
                return false;
            }
            type = ValueType::IntegerPointer;
        } else if (isCurrentToken(TokenType::INTEGER_TYPE)) {
            type = ValueType::Integer;
        } else if (isCurrentToken(TokenType::BOOLEAN_TYPE)) {
            type = ValueType::Boolean;
        } else {
            reportUnexpectedToken("'integer' или 'boolean'");
            return false;
        }
        ++position;
        for (int i = firstName; i < result.symbols.count; ++i) {
            result.symbols.entries[i].type = type;
        }
        return true;
    }

    bool readProcedure() {
        ++position;
        const Token* name = currentToken();
        if (!readRequiredToken(TokenType::IDENTIFIER, "имя процедуры")) return false;
        if (!addSymbol(*name, SymbolKind::Procedure)) return false;
        scope = result.symbols.count - 1;
        Symbol& procedure = result.symbols.entries[scope];
        procedure.type = ValueType::NoValue;
        if (isCurrentToken(TokenType::LEFT_PAREN)) {
            ++position;
            if (!isCurrentToken(TokenType::RIGHT_PAREN)) {
                if (!readDeclaration(SymbolKind::Parameter)) return false;
                while (isCurrentToken(TokenType::SEMICOLON)) {
                    ++position;
                    if (!readDeclaration(SymbolKind::Parameter)) return false;
                }
            }
            if (!readRequiredToken(TokenType::RIGHT_PAREN, "')'")) return false;
        }
        // Параметры идут непосредственно за именем процедуры, до локальных объявлений.
        procedure.parameterCount = result.symbols.count - scope - 1;
        if (!readRequiredToken(TokenType::SEMICOLON, "';'")) return false;
        if (!readDeclarations()) return false;
        if (!readBlock(procedure.body)) return false;
        scope = procedure.scope;
        return readRequiredToken(TokenType::SEMICOLON, "';'");
    }

    bool readDeclarations() {
        if (isCurrentToken(TokenType::CONST)) {
            ++position;
            do {
                if (!readConstant()) return false;
            } while (isCurrentToken(TokenType::IDENTIFIER));
        }
        if (isCurrentToken(TokenType::VAR)) {
            ++position;
            do {
                if (!readDeclaration(SymbolKind::Variable)) return false;
                if (!readRequiredToken(TokenType::SEMICOLON, "';'")) return false;
            } while (isCurrentToken(TokenType::IDENTIFIER));
        }
        while (isCurrentToken(TokenType::PROCEDURE)) {
            if (!readProcedure()) return false;
        }
        return true;
    }

    bool readBlock(int& first) {
        if (!readRequiredToken(TokenType::BEGIN_KW, "'begin'")) return false;
        int* link = &first;
        while (!isCurrentToken(TokenType::END_KW)) {
            if (!readStatement(*link)) return false;
            link = &result.program.statements[*link].next;
            if (!isCurrentToken(TokenType::SEMICOLON)) break;
            const Token& separator = tokens[position];
            ++position;
            if (isCurrentToken(TokenType::ELSE)) {
                reportError(separator, "перед 'else' нельзя ставить ';'");
                return false;
            }
        }
        return readRequiredToken(TokenType::END_KW, "'end'");
    }

    bool readStatement(int& index) {
        Program& ast = result.program;
        const Token* start = currentToken();
        if (!start) {
            reportUnexpectedToken("оператор");
            return false;
        }
        if (ast.statementCount >= MAX_STATEMENTS) {
            const char* limit = isCurrentToken(TokenType::IDENTIFIER) && assignmentCount == MAX_STATEMENTS
                ? "превышен лимит присваиваний: " : "превышен лимит операторов: ";
            reportError(*start, limit + std::to_string(MAX_STATEMENTS));
            return false;
        }
        index = ast.statementCount;
        ++ast.statementCount;
        Statement& node = ast.statements[index];
        if (isCurrentToken(TokenType::BEGIN_KW)) {
            node.kind = StatementKind::Block;
            return readBlock(node.first);
        }
        if (isCurrentToken(TokenType::IF)) return readIf(node);
        if (!readRequiredToken(TokenType::IDENTIFIER, "имя получателя присваивания")) return false;
        if (isCurrentToken(TokenType::LEFT_PAREN)) return readCall(node, *start);
        ++assignmentCount;
        return readAssignment(node, *start);
    }

    bool readIf(Statement& node) {
        node.kind = StatementKind::If;
        ++position;
        const Token* start = currentToken();
        node.expression = readExpression(0);
        if (node.expression == NO_EXPRESSION) return false;
        const ValueType type = result.program.expressions[node.expression].type;
        if (type != ValueType::Boolean) {
            reportError(*start, std::string("условие if должно иметь тип boolean, получен ") + typeName(type));
            return false;
        }
        if (!readRequiredToken(TokenType::THEN, "'then'")) return false;
        if (!readStatement(node.first)) return false;
        if (isCurrentToken(TokenType::ELSE)) {
            ++position;
            return readStatement(node.alternative);
        }
        return true;
    }

    bool readCall(Statement& node, const Token& name) {
        node.kind = StatementKind::Call;
        node.target = resolveSymbol(name);
        if (node.target < 0) return false;
        const Symbol& procedure = result.symbols.entries[node.target];
        if (procedure.kind != SymbolKind::Procedure) {
            reportError(name, "имя '" + name.lexeme + "' не является процедурой");
            return false;
        }
        ++position;
        int count = 0;
        int* link = &node.expression;
        if (!isCurrentToken(TokenType::RIGHT_PAREN)) {
            while (true) {
                const Token* start = currentToken();
                const int argument = readExpression(0);
                if (argument == NO_EXPRESSION) return false;
                if (count >= procedure.parameterCount) {
                    reportError(*start, "лишний аргумент процедуры '" + name.lexeme + "'");
                    return false;
                }
                const Symbol& parameter = result.symbols.entries[node.target + 1 + count];
                Expression& value = result.program.expressions[argument];
                if (value.type != parameter.type) {
                    reportError(*start, "аргумент '" + parameter.name + "': ожидался " + typeName(parameter.type) +
                                        ", получен " + typeName(value.type));
                    return false;
                }
                *link = argument;
                link = &value.nextArgument;
                ++count;
                if (!isCurrentToken(TokenType::COMMA)) break;
                ++position;
            }
        }
        if (!readRequiredToken(TokenType::RIGHT_PAREN, "')'")) return false;
        if (count != procedure.parameterCount) {
            reportError(name, "недостаточно аргументов процедуры '" + name.lexeme + "'");
            return false;
        }
        return true;
    }

    bool readDereference(ValueType& type) {
        if (type != ValueType::IntegerPointer) {
            reportError(tokens[position], "разыменование требует ^integer");
            return false;
        }
        ++position;
        type = ValueType::Integer;
        return true;
    }

    bool readAssignment(Statement& node, const Token& target) {
        Program& ast = result.program;
        const int targetIndex = resolveSymbol(target);
        if (targetIndex < 0) return false;
        const Symbol& symbol = result.symbols.entries[targetIndex];
        if (symbol.kind == SymbolKind::Constant) {
            reportError(target, "нельзя присваивать значение константе '" + target.lexeme + "'");
            return false;
        }
        if (symbol.kind == SymbolKind::Procedure) {
            reportError(target, "для вызова процедуры '" + target.lexeme + "' нужны скобки");
            return false;
        }
        ValueType targetType = symbol.type;
        if (isCurrentToken(TokenType::CARET)) {
            if (!readDereference(targetType)) return false;
            node.indirect = true;
        }
        if (!readRequiredToken(TokenType::ASSIGN, "':='")) return false;

        const Token* expressionStart = currentToken();
        const int expressionIndex = readExpression(0);
        if (expressionIndex == NO_EXPRESSION) return false;

        const ValueType expressionType = ast.expressions[expressionIndex].type;
        if (targetType != expressionType) {
            reportError(*expressionStart, std::string("нельзя присвоить ") + typeName(expressionType) +
                                          " переменной типа " + typeName(targetType));
            return false;
        }
        node.target = targetIndex;
        node.expression = expressionIndex;
        return true;
    }

    int addExpression(const Token& token, const Expression& node) {
        Program& ast = result.program;
        if (ast.expressionCount >= MAX_EXPRESSIONS) {
            reportError(token, "превышен лимит узлов выражений: " + std::to_string(MAX_EXPRESSIONS));
            return NO_EXPRESSION;
        }
        const int index = ast.expressionCount;
        ast.expressions[index] = node;
        ++ast.expressionCount;
        return index;
    }

    int addOperation(const Token& token, Operation operation, int left, int right = NO_EXPRESSION) {
        if (left == NO_EXPRESSION) return NO_EXPRESSION;

        ValueType operandType = ValueType::Integer;
        if (operation == Operation::Not || operation == Operation::And || operation == Operation::Or) {
            operandType = ValueType::Boolean;
        }

        const bool hasRightOperand = right != NO_EXPRESSION;
        const Expression* expressions = result.program.expressions;
        const bool leftMatches = expressions[left].type == operandType;
        const bool rightMatches = !hasRightOperand || expressions[right].type == operandType;
        if (!leftMatches || !rightMatches) {
            const char* operands = hasRightOperand ? "операндов" : "операнда";
            reportError(token, "операция '" + token.lexeme + "' требует " + operands + " типа " + typeName(operandType));
            return NO_EXPRESSION;
        }

        Expression node;
        node.kind = hasRightOperand ? ExpressionKind::Binary : ExpressionKind::Unary;
        node.type = comparisonOperator(token.type) == Operation::None ? operandType : ValueType::Boolean;
        node.operation = operation;
        node.left = left;
        node.right = right;
        return addExpression(token, node);
    }

    bool checkNesting(const Token& token, int depth) {
        if (depth < MAX_EXPRESSION_NESTING) return true;
        reportError(token, "превышен предел вложенности выражения: " + std::to_string(MAX_EXPRESSION_NESTING));
        return false;
    }

    int readExpression(int depth) {
        int left = readConjunction(depth);
        while (left != NO_EXPRESSION && isCurrentToken(TokenType::OR)) {
            const Token& token = tokens[position];
            ++position;
            const int right = readConjunction(depth);
            if (right == NO_EXPRESSION) return NO_EXPRESSION;
            left = addOperation(token, Operation::Or, left, right);
        }
        return left;
    }

    int readConjunction(int depth) {
        int left = readNegation(depth);
        while (left != NO_EXPRESSION && isCurrentToken(TokenType::AND)) {
            const Token& token = tokens[position];
            ++position;
            const int right = readNegation(depth);
            if (right == NO_EXPRESSION) return NO_EXPRESSION;
            left = addOperation(token, Operation::And, left, right);
        }
        return left;
    }

    int readNegation(int depth) {
        if (!isCurrentToken(TokenType::NOT)) return readComparison(depth);
        const Token& token = tokens[position];
        if (!checkNesting(token, depth)) return NO_EXPRESSION;
        ++position;
        const int operand = readNegation(depth + 1);
        return addOperation(token, Operation::Not, operand);
    }

    Operation comparisonOperator(TokenType type) const {
        switch (type) {
            case TokenType::EQUAL: return Operation::Equal;
            case TokenType::NOT_EQUAL: return Operation::NotEqual;
            case TokenType::LESS: return Operation::Less;
            case TokenType::LESS_EQUAL: return Operation::LessEqual;
            case TokenType::GREATER: return Operation::Greater;
            case TokenType::GREATER_EQUAL: return Operation::GreaterEqual;
            default: return Operation::None;
        }
    }

    int readComparison(int depth) {
        const int left = readSum(depth);
        const Token* token = currentToken();
        if (left == NO_EXPRESSION || !token) return left;
        const Operation operation = comparisonOperator(token->type);
        if (operation == Operation::None) return left;
        ++position;
        const int right = readSum(depth);
        if (right == NO_EXPRESSION) return NO_EXPRESSION;
        const int comparison = addOperation(*token, operation, left, right);
        if (comparison == NO_EXPRESSION) return NO_EXPRESSION;
        const Token* next = currentToken();
        if (next && comparisonOperator(next->type) != Operation::None) {
            reportError(*next, "цепочки сравнений недопустимы");
            return NO_EXPRESSION;
        }
        return comparison;
    }

    int readSum(int depth) {
        int left = readProduct(depth);
        while (left != NO_EXPRESSION) {
            const Token* token = currentToken();
            if (token == nullptr) break;
            if (token->type != TokenType::PLUS && token->type != TokenType::MINUS) break;

            const Operation operation = token->type == TokenType::PLUS ? Operation::Add : Operation::Subtract;
            ++position;
            const int right = readProduct(depth);
            if (right == NO_EXPRESSION) return NO_EXPRESSION;
            left = addOperation(*token, operation, left, right);
        }
        return left;
    }

    int readProduct(int depth) {
        int left = readUnary(depth);
        while (left != NO_EXPRESSION) {
            const Token* token = currentToken();
            if (token == nullptr) break;

            Operation operation;
            if (token->type == TokenType::STAR) {
                operation = Operation::Multiply;
            } else if (token->type == TokenType::IDENTIFIER && normalize(token->lexeme) == "div") {
                operation = Operation::Divide;
            } else {
                break;
            }

            ++position;
            const int right = readUnary(depth);
            if (right == NO_EXPRESSION) return NO_EXPRESSION;
            left = addOperation(*token, operation, left, right);
        }
        return left;
    }

    int readUnary(int depth) {
        if (!isCurrentToken(TokenType::PLUS) && !isCurrentToken(TokenType::MINUS)) return readPrimary(depth);
        const Token& token = tokens[position];
        if (!checkNesting(token, depth)) return NO_EXPRESSION;
        ++position;
        if (token.type == TokenType::MINUS && isIntegerLiteral()) {
            return readInteger(&token);
        }
        const Operation operation = token.type == TokenType::PLUS ? Operation::Positive : Operation::Negative;
        const int operand = readUnary(depth + 1);
        return addOperation(token, operation, operand);
    }

    int readPrimary(int depth) {
        const Token* token = currentToken();
        if (isCurrentToken(TokenType::LEFT_PAREN)) {
            if (!checkNesting(*token, depth)) return NO_EXPRESSION;
            ++position;
            const int expression = readExpression(depth + 1);
            if (expression == NO_EXPRESSION) return NO_EXPRESSION;
            if (!readRequiredToken(TokenType::RIGHT_PAREN, "')'")) return NO_EXPRESSION;
            return expression;
        }
        if (isIntegerLiteral()) return readInteger();

        if (isCurrentToken(TokenType::AT)) {
            ++position;
            const Token* name = currentToken();
            if (!readRequiredToken(TokenType::IDENTIFIER, "имя переменной после '@'")) return NO_EXPRESSION;
            Expression address;
            address.symbol = resolveSymbol(*name);
            if (address.symbol < 0) return NO_EXPRESSION;
            const Symbol& target = result.symbols.entries[address.symbol];
            if (target.kind == SymbolKind::Constant || target.type != ValueType::Integer) {
                reportError(*name, "операция '@' требует изменяемый integer");
                return NO_EXPRESSION;
            }
            address.kind = ExpressionKind::Address;
            address.type = ValueType::IntegerPointer;
            return addExpression(*token, address);
        }
        if (token == nullptr || token->type != TokenType::IDENTIFIER) {
            reportUnexpectedToken("выражение");
            return NO_EXPRESSION;
        }

        const std::string name = normalize(token->lexeme);
        Expression node;
        if (name == "true" || name == "false") {
            node.kind = ExpressionKind::BooleanLiteral;
            node.type = ValueType::Boolean;
            node.value = name == "true";
        } else if (!isCurrentToken(TokenType::IDENTIFIER)) {
            reportUnexpectedToken("выражение");
            return NO_EXPRESSION;
        } else {
            node.symbol = resolveSymbol(*token);
            if (node.symbol < 0) return NO_EXPRESSION;
            const Symbol& symbol = result.symbols.entries[node.symbol];
            if (symbol.kind == SymbolKind::Procedure) {
                reportError(*token, "процедура не возвращает значение");
                return NO_EXPRESSION;
            }
            node.kind = symbol.kind == SymbolKind::Constant ? ExpressionKind::Constant : ExpressionKind::Variable;
            node.type = symbol.type;
        }
        ++position;
        if (node.kind == ExpressionKind::Variable && isCurrentToken(TokenType::CARET)) {
            if (!readDereference(node.type)) return NO_EXPRESSION;
            node.kind = ExpressionKind::Dereference;
        }
        return addExpression(*token, node);
    }

    int integerMagnitude(const Token& token, const Token* minus) {
        const bool isHex = token.type == TokenType::HEX_INTEGER;
        if (isHex && (token.lexeme.empty() || token.lexeme.front() != '$')) {
            reportError(token, "некорректный целочисленный литерал '" + token.lexeme + "'");
            return NO_EXPRESSION;
        }
        const int base = isHex ? 16 : 10;
        const int limit = minus == nullptr ? 32767 : 32768;
        const std::size_t firstDigit = isHex ? 1 : 0;
        if (firstDigit == token.lexeme.size()) {
            reportError(token, "пустой целочисленный литерал");
            return NO_EXPRESSION;
        }
        int number = 0;
        for (std::size_t i = firstDigit; i < token.lexeme.size(); ++i) {
            const char c = lowerAscii(token.lexeme[i]);
            int digit = -1;
            if (c >= '0' && c <= '9') digit = c - '0';
            if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            if (digit < 0 || digit >= base) {
                reportError(token, "некорректный целочисленный литерал '" + token.lexeme + "'");
                return NO_EXPRESSION;
            }
            if (number > (limit - digit) / base) {
                const std::string literal = minus == nullptr ? token.lexeme : "-" + token.lexeme;
                reportError(token, "целочисленный литерал вне диапазона -32768…32767: '" + literal + "'");
                return NO_EXPRESSION;
            }
            number = number * base + digit;
        }
        return number;
    }

    int readInteger(const Token* minus = nullptr) {
        const Token& token = tokens[position];
        ++position;
        const int number = integerMagnitude(token, minus);
        if (number < 0) return NO_EXPRESSION;
        Expression node;
        node.value = number == 32768 ? -32768 : number;
        const int literal = addExpression(token, node);
        if (minus == nullptr || number == 32768) return literal;
        return addOperation(*minus, Operation::Negative, literal);
    }

public:
    Parser(const TokenStorage& inputTokens, Result& outputResult, Diagnostic& outputDiagnostic)
        : tokens(inputTokens), result(outputResult), diagnostic(outputDiagnostic) {}

    bool readProgram() {
        if (!readRequiredToken(TokenType::PROGRAM, "'program'")) return false;
        if (!readRequiredToken(TokenType::IDENTIFIER, "имя программы")) return false;
        if (!readRequiredToken(TokenType::SEMICOLON, "';'")) return false;

        if (!readDeclarations()) return false;
        if (!readBlock(result.program.first)) return false;
        if (!readRequiredToken(TokenType::DOT, "'.'")) return false;
        if (!readRequiredToken(TokenType::END_OF_FILE, "конец ввода")) return false;

        const Token* extra = currentToken();
        if (extra != nullptr) {
            reportError(*extra, "лишний токен после конца ввода: '" + extra->lexeme + "'");
            return false;
        }
        return true;
    }
};

void printExpression(std::ostream& out, const Result& result, int index, int indent) {
    const Expression& node = result.program.expressions[index];
    out << std::string(indent, ' ');
    switch (node.kind) {
        case ExpressionKind::IntegerLiteral:
            out << "IntegerLiteral: " << node.value << '\n';
            break;
        case ExpressionKind::BooleanLiteral:
            out << "BooleanLiteral: " << (node.value ? "true" : "false") << '\n';
            break;
        case ExpressionKind::Variable:
        case ExpressionKind::Constant:
            out << (node.kind == ExpressionKind::Variable ? "Variable: " : "Constant: ")
                << result.symbols.entries[node.symbol].name << '\n';
            break;
        case ExpressionKind::Address:
        case ExpressionKind::Dereference:
            out << (node.kind == ExpressionKind::Address ? "Address: " : "Dereference: ")
                << result.symbols.entries[node.symbol].name << " : " << typeName(node.type) << '\n';
            break;
        case ExpressionKind::Unary:
        case ExpressionKind::Binary:
            out << (node.kind == ExpressionKind::Unary ? "Unary: " : "Binary: ")
                << operationName(node.operation) << " : " << typeName(node.type) << '\n';
            printExpression(out, result, node.left, indent + 2);
            if (node.kind == ExpressionKind::Binary) printExpression(out, result, node.right, indent + 2);
            break;
    }
}

void printStatements(std::ostream& out, const Result& result, int index, int indent) {
    const std::string pad(indent, ' ');
    while (index != NO_STATEMENT) {
        const Statement& node = result.program.statements[index];
        switch (node.kind) {
            case StatementKind::Call:
                out << pad << "Call: " << result.symbols.entries[node.target].name << '\n';
                for (int arg = node.expression; arg != NO_EXPRESSION; arg = result.program.expressions[arg].nextArgument) {
                    printExpression(out, result, arg, indent + 2);
                }
                break;
            case StatementKind::Assignment:
                out << pad << "Assignment\n" << pad << "  Target: " << result.symbols.entries[node.target].name
                    << (node.indirect ? "^" : "") << '\n';
                printExpression(out, result, node.expression, indent + 2);
                break;
            case StatementKind::Block:
                out << pad << "Block\n";
                printStatements(out, result, node.first, indent + 2);
                break;
            case StatementKind::If:
                out << pad << "If\n" << pad << "  Condition\n";
                printExpression(out, result, node.expression, indent + 4);
                out << pad << "  Then\n";
                printStatements(out, result, node.first, indent + 4);
                if (node.alternative != NO_STATEMENT) {
                    out << pad << "  Else\n";
                    printStatements(out, result, node.alternative, indent + 4);
                }
                break;
        }
        index = node.next;
    }
}

}

bool parse(const TokenStorage& tokens, Result& result, Diagnostic& diagnostic) {
    result = Result{};
    diagnostic = Diagnostic{};
    Parser parser(tokens, result, diagnostic);
    if (parser.readProgram()) return true;

    result = Result{};
    return false;
}

static void printDeclarations(std::ostream& out, const Result& result, int scope, int indent) {
    const std::string pad(indent, ' ');
    for (int i = scope + 1; i < result.symbols.count; ++i) {
        const Symbol& entry = result.symbols.entries[i];
        if (entry.scope != scope) continue;
        if (entry.kind == SymbolKind::Procedure) {
            out << pad << "Procedure: " << entry.name << '\n';
            printDeclarations(out, result, i, indent + 2);
            out << pad << "  Block\n";
            printStatements(out, result, entry.body, indent + 4);
            continue;
        }
        out << pad;
        if (entry.kind == SymbolKind::Parameter) out << "Parameter: ";
        else if (entry.kind == SymbolKind::Constant) out << "ConstDeclaration: ";
        else out << "VarDeclaration: ";
        out << entry.name << " : " << typeName(entry.type);
        if (entry.kind == SymbolKind::Constant) {
            out << " = ";
            if (entry.type == ValueType::Boolean) out << (entry.value ? "true" : "false");
            else out << entry.value;
        }
        out << '\n';
    }
}

void printResult(std::ostream& out, const Result& result) {
    out << "Program\n";
    printDeclarations(out, result, GLOBAL_SCOPE, 2);
    out << "  Block\n";
    printStatements(out, result, result.program.first, 4);
    out << "Таблица символов\nИмя | Категория | Тип | Область | Объявление\n";
    for (int i = 0; i < result.symbols.count; ++i) {
        const Symbol& entry = result.symbols.entries[i];
        out << entry.name << " | ";
        switch (entry.kind) {
            case SymbolKind::Procedure: out << "процедура"; break;
            case SymbolKind::Parameter: out << "параметр"; break;
            case SymbolKind::Constant: out << "константа"; break;
            case SymbolKind::Variable: out << "переменная"; break;
        }
        std::string path;
        for (int owner = entry.scope; owner != GLOBAL_SCOPE; owner = result.symbols.entries[owner].scope) {
            if (!path.empty()) path = "." + path;
            path = result.symbols.entries[owner].name + path;
        }
        out << " | " << typeName(entry.type) << " | " << (path.empty() ? "глобальная" : path)
            << " | " << entry.line << ':' << entry.column << '\n';
    }
}

void printDiagnostic(std::ostream& out, const Diagnostic& diagnostic) {
    out << diagnostic.line << ':' << diagnostic.column << ": " << diagnostic.message << '\n';
}

}
