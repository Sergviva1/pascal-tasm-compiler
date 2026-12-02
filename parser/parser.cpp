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
    return type == ValueType::Integer ? "integer" : "boolean";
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

    const Token* currentToken() const {
        if (position >= tokens.size()) return nullptr;
        return &tokens[position];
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

    int findSymbol(const std::string& name) const {
        const SymbolTable& table = result.symbols;
        for (int i = 0; i < table.count; ++i) {
            if (table.entries[i].name == name) return i;
        }
        return -1;
    }

    int resolveSymbol(const Token& token) {
        const int index = findSymbol(normalize(token.lexeme));
        if (index < 0) reportError(token, "имя '" + token.lexeme + "' не объявлено");
        return index;
    }

    bool addSymbol(const Token& token) {
        std::string name = normalize(token.lexeme);
        SymbolTable& table = result.symbols;
        const int index = findSymbol(name);
        if (index >= 0) {
            const Symbol& previous = table.entries[index];
            reportError(token, "повторное объявление '" + token.lexeme +
                               "' (первое объявление: " + std::to_string(previous.line) + ":" +
                               std::to_string(previous.column) + ")");
            return false;
        }
        if (table.count >= MAX_VARIABLES) {
            reportError(token, "превышен лимит объявленных переменных: " + std::to_string(MAX_VARIABLES));
            return false;
        }
        table.entries[table.count] = {std::move(name), ValueType::Integer, token.line, token.column};
        ++table.count;
        return true;
    }

    bool readDeclaration() {
        const int firstName = result.symbols.count;
        while (true) {
            const Token* name = currentToken();
            if (!readRequiredToken(TokenType::IDENTIFIER, "имя переменной")) return false;
            if (!addSymbol(*name)) return false;

            if (!isCurrentToken(TokenType::COMMA)) break;
            ++position;
        }

        if (!readRequiredToken(TokenType::COLON, "':'")) return false;
        ValueType type;
        if (isCurrentToken(TokenType::INTEGER_TYPE)) {
            type = ValueType::Integer;
        } else if (isCurrentToken(TokenType::BOOLEAN_TYPE)) {
            type = ValueType::Boolean;
        } else {
            reportUnexpectedToken("'integer' или 'boolean'");
            return false;
        }
        ++position;
        if (!readRequiredToken(TokenType::SEMICOLON, "';'")) return false;
        for (int i = firstName; i < result.symbols.count; ++i) {
            result.symbols.entries[i].type = type;
        }
        return true;
    }

    bool readBlock() {
        if (!readRequiredToken(TokenType::BEGIN_KW, "'begin'")) return false;

        while (!isCurrentToken(TokenType::END_KW)) {
            if (!readAssignment()) return false;

            if (!isCurrentToken(TokenType::SEMICOLON)) break;
            ++position;
        }

        return readRequiredToken(TokenType::END_KW, "'end'");
    }

    bool readAssignment() {
        const Token* target = currentToken();
        if (!readRequiredToken(TokenType::IDENTIFIER, "имя получателя присваивания")) return false;
        if (!readRequiredToken(TokenType::ASSIGN, "':='")) return false;

        Program& ast = result.program;
        if (ast.statementCount >= MAX_ASSIGNMENTS) {
            reportError(*target, "превышен лимит присваиваний: " + std::to_string(MAX_ASSIGNMENTS));
            return false;
        }
        const int targetIndex = resolveSymbol(*target);
        if (targetIndex < 0) return false;

        const Token* expressionStart = currentToken();
        const int expressionIndex = readExpression(0);
        if (expressionIndex == NO_EXPRESSION) return false;

        const ValueType targetType = result.symbols.entries[targetIndex].type;
        const ValueType expressionType = ast.expressions[expressionIndex].type;
        if (targetType != expressionType) {
            reportError(*expressionStart, std::string("нельзя присвоить ") + typeName(expressionType) +
                                          " переменной типа " + typeName(targetType));
            return false;
        }
        ast.statements[ast.statementCount] = {targetIndex, expressionIndex};
        ++ast.statementCount;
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
        node.type = operandType;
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
        if (!isCurrentToken(TokenType::NOT)) return readSum(depth);
        const Token& token = tokens[position];
        if (!checkNesting(token, depth)) return NO_EXPRESSION;
        ++position;
        const int operand = readNegation(depth + 1);
        return addOperation(token, Operation::Not, operand);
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
        if (token.type == TokenType::MINUS && isCurrentToken(TokenType::DECIMAL_INTEGER)) {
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
        if (isCurrentToken(TokenType::DECIMAL_INTEGER)) return readInteger();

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
        } else if (name == "div") {
            reportUnexpectedToken("выражение");
            return NO_EXPRESSION;
        } else {
            node.kind = ExpressionKind::Variable;
            node.symbol = resolveSymbol(*token);
            if (node.symbol < 0) return NO_EXPRESSION;
            node.type = result.symbols.entries[node.symbol].type;
        }
        ++position;
        return addExpression(*token, node);
    }

    int readInteger(const Token* minus = nullptr) {
        const Token& token = tokens[position];
        ++position;
        const bool isHex = !token.lexeme.empty() && token.lexeme.front() == '$';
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

        if (isCurrentToken(TokenType::VAR)) {
            ++position;
            if (!readDeclaration()) return false;
            while (isCurrentToken(TokenType::IDENTIFIER)) {
                if (!readDeclaration()) return false;
            }
        }

        if (!readBlock()) return false;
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
            out << "Variable: " << result.symbols.entries[node.symbol].name << '\n';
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

}

bool parse(const TokenStorage& tokens, Result& result, Diagnostic& diagnostic) {
    result = Result{};
    diagnostic = Diagnostic{};
    Parser parser(tokens, result, diagnostic);
    if (parser.readProgram()) return true;

    result = Result{};
    return false;
}

void printResult(std::ostream& out, const Result& result) {
    const Program& ast = result.program;
    out << "Program\n";
    for (int i = 0; i < result.symbols.count; ++i) {
        const Symbol& entry = result.symbols.entries[i];
        out << "  VarDeclaration: " << entry.name << " : " << typeName(entry.type) << '\n';
    }
    out << "  Block\n";
    for (int i = 0; i < ast.statementCount; ++i) {
        const Assignment& node = ast.statements[i];
        out << "    Assignment\n      Target: " << result.symbols.entries[node.target].name << '\n';
        printExpression(out, result, node.expression, 6);
    }
    out << "Таблица символов\nИмя | Категория | Тип | Область | Объявление\n";
    for (int i = 0; i < result.symbols.count; ++i) {
        const Symbol& entry = result.symbols.entries[i];
        out << entry.name << " | переменная | " << typeName(entry.type) << " | глобальная | "
            << entry.line << ':' << entry.column << '\n';
    }
}

void printDiagnostic(std::ostream& out, const Diagnostic& diagnostic) {
    out << diagnostic.line << ':' << diagnostic.column << ": " << diagnostic.message << '\n';
}

}
