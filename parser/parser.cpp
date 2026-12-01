#include "parser.hpp"
#include <ostream>
#include <utility>

namespace pascal::parser {

namespace { // Внутренние детали, доступные только в этом .cpp.

std::string normalize(std::string name) {
    for (char& c : name) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return name;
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
        return token != nullptr && token->type == type;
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

    bool addSymbol(const Token& token) {
        std::string name = normalize(token.lexeme);
        SymbolTable& table = result.symbols;
        for (int i = 0; i < table.count; ++i) {
            const Symbol& previous = table.entries[i];
            if (previous.name == name) {
                reportError(token, "повторное объявление '" + token.lexeme +
                                   "' (первое объявление: " + std::to_string(previous.line) + ":" +
                                   std::to_string(previous.column) + ")");
                return false;
            }
        }
        Program& ast = result.program;
        if (table.count >= CAPACITY || ast.variableCount >= CAPACITY) {
            reportError(token, "превышен лимит объявленных переменных: " + std::to_string(CAPACITY));
            return false;
        }
        ast.variables[ast.variableCount] = name;
        ++ast.variableCount;
        table.entries[table.count] = {std::move(name), token.line, token.column};
        ++table.count;
        return true;
    }

    bool readDeclaration() {
        while (true) {
            const Token* name = currentToken();
            if (!readRequiredToken(TokenType::IDENTIFIER, "имя переменной")) return false;
            if (!addSymbol(*name)) return false;

            if (!isCurrentToken(TokenType::COMMA)) break;
            ++position;
        }

        if (!readRequiredToken(TokenType::COLON, "':'")) return false;
        if (!readRequiredToken(TokenType::INTEGER_TYPE, "'integer'")) return false;
        if (!readRequiredToken(TokenType::SEMICOLON, "';'")) return false;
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

        Assignment node;
        node.target = normalize(target->lexeme);
        if (!readValue(node.expression)) return false;

        Program& ast = result.program;
        if (ast.statementCount >= CAPACITY) {
            reportError(*target, "превышен лимит присваиваний: " + std::to_string(CAPACITY));
            return false;
        }
        ast.statements[ast.statementCount] = std::move(node);
        ++ast.statementCount;
        return true;
    }

    bool readValue(Expression& node) {
        const Token* token = currentToken();
        if (isCurrentToken(TokenType::IDENTIFIER)) {
            node.kind = VARIABLE;
            node.name = normalize(token->lexeme);
            ++position;
            return true;
        }
        if (!readRequiredToken(TokenType::DECIMAL_INTEGER, "десятичное число или имя переменной")) {
            return false;
        }

        constexpr int maxInteger = 32767;
        int number = 0;
        if (token->lexeme.empty()) {
            reportError(*token, "пустой десятичный литерал");
            return false;
        }
        for (char c : token->lexeme) {
            if (c < '0' || c > '9') {
                reportError(*token, "некорректный десятичный литерал '" + token->lexeme + "'");
                return false;
            }
            const int digit = c - '0';
            // Проверяем предел до того, как допишем очередную цифру.
            if (number > (maxInteger - digit) / 10) {
                reportError(*token, "десятичный литерал вне диапазона 0…32767: '" + token->lexeme + "'");
                return false;
            }
            number = number * 10 + digit;
        }
        node.kind = NUMBER;
        node.number = number;
        return true;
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

} // анонимный namespace

bool parse(const TokenStorage& tokens, Result& result, Diagnostic& diagnostic) {
    result = Result{};
    diagnostic = Diagnostic{};
    Result candidate;
    Parser parser(tokens, candidate, diagnostic);
    if (!parser.readProgram()) return false;
    result = std::move(candidate);
    return true;
}

void printResult(std::ostream& out, const Result& result) {
    const Program& ast = result.program;
    out << "Program\n";
    for (int i = 0; i < ast.variableCount; ++i) {
        out << "  VarDeclaration: " << ast.variables[i] << " : integer\n";
    }
    out << "  Block\n";
    for (int i = 0; i < ast.statementCount; ++i) {
        const Assignment& node = ast.statements[i];
        out << "    Assignment\n      Target: " << node.target << '\n';
        if (node.expression.kind == NUMBER) {
            out << "      IntegerLiteral: " << node.expression.number << '\n';
        } else {
            out << "      Variable: " << node.expression.name << '\n';
        }
    }
    out << "Таблица символов\nИмя | Категория | Тип | Область | Объявление\n";
    for (int i = 0; i < result.symbols.count; ++i) {
        const Symbol& entry = result.symbols.entries[i];
        out << entry.name << " | переменная | integer | глобальная | " << entry.line << ':' << entry.column << '\n';
    }
}

void printDiagnostic(std::ostream& out, const Diagnostic& diagnostic) {
    out << diagnostic.line << ':' << diagnostic.column << ": " << diagnostic.message << '\n';
}

} // namespace pascal::parser
