#include "Lexer.h"
#include <cctype>
#include <iostream>
#include <limits>

using namespace std;

static TokenType keywordType(const string& word, bool& found) {
    struct Keyword { const char* text; TokenType type; };
    static const Keyword keywords[] = {
        {"program", TokenType::PROGRAM}, {"var", TokenType::VAR},
        {"begin", TokenType::BEGIN_KW}, {"end", TokenType::END_KW},
        {"integer", TokenType::INTEGER_TYPE}, {"real", TokenType::REAL_TYPE},
        {"boolean", TokenType::BOOLEAN_TYPE}, {"char", TokenType::CHAR_TYPE},
        {"string", TokenType::STRING_TYPE}, {"const", TokenType::CONST},
        {"type", TokenType::TYPE}, {"procedure", TokenType::PROCEDURE},
        {"function", TokenType::FUNCTION}, {"if", TokenType::IF},
        {"then", TokenType::THEN}, {"else", TokenType::ELSE},
        {"while", TokenType::WHILE}, {"do", TokenType::DO},
        {"for", TokenType::FOR}, {"to", TokenType::TO},
        {"downto", TokenType::DOWNTO}, {"repeat", TokenType::REPEAT},
        {"until", TokenType::UNTIL}, {"array", TokenType::ARRAY},
        {"of", TokenType::OF}, {"record", TokenType::RECORD},
        {"not", TokenType::NOT}, {"and", TokenType::AND},
        {"or", TokenType::OR}
    };

    for (const Keyword& item : keywords) {
        if (word == item.text) {
            found = true;
            return item.type;
        }
    }
    found = false;
    return TokenType::IDENTIFIER;
}

static int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

Lexer::Lexer(const string& text)
    : source(text), position(0), line(1), column(1), hasError(false), storageError(false) {}

char Lexer::current() const {
    return position < source.size() ? source[position] : '\0';
}

char Lexer::peek(size_t offset) const {
    return position + offset < source.size() ? source[position + offset] : '\0';
}

char Lexer::advance() {
    if (position >= source.size()) return '\0';
    char c = source[position++];
    if (c == '\n') {
        ++line;
        column = 1;
    } else {
        ++column;
    }
    return c;
}

void Lexer::skipWhitespace() {
    while (current() != '\0' && isspace(static_cast<unsigned char>(current())))
        advance();
}

bool Lexer::addToken(TokenType type, const string& lexeme, int tokenLine, int tokenColumn) {
    if (!tokens.add(Token{type, lexeme, tokenLine, tokenColumn})) {
        if (!storageError) {
            cerr << "Ошибка: недостаточно памяти для хранения токенов (строка "
                 << tokenLine << ", столбец " << tokenColumn << ")\n";
        }
        storageError = true;
        hasError = true;
        return false;
    }
    return true;
}

void Lexer::reportError(const string& message, int errorLine, int errorColumn) {
    cerr << "Лексическая ошибка: " << message
         << " (строка " << errorLine
         << ", столбец " << errorColumn << ")\n";
    hasError = true;
}

void Lexer::readIdentifierOrKeyword() {
    int startLine = line, startColumn = column;
    string lexeme;

    while (isalnum(static_cast<unsigned char>(current())) || current() == '_')
        lexeme += advance();

    string lowered = lexeme;
    for (char& c : lowered)
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));

    bool found = false;
    TokenType type = keywordType(lowered, found);
    addToken(type, lexeme, startLine, startColumn);
}

void Lexer::readNumber() {
    int startLine = line, startColumn = column;
    string lexeme;
    unsigned long long value = 0;
    bool overflow = false;

    while (isdigit(static_cast<unsigned char>(current()))) {
        int digit = advance() - '0';
        lexeme += static_cast<char>('0' + digit);
        if (value > (2147483647ULL - static_cast<unsigned long long>(digit)) / 10ULL)
            overflow = true;
        else if (!overflow)
            value = value * 10ULL + static_cast<unsigned long long>(digit);
    }

    if (isalpha(static_cast<unsigned char>(current())) || current() == '_') {
        while (isalnum(static_cast<unsigned char>(current())) || current() == '_')
            lexeme += advance();
        reportError("неверный формат десятичного числа '" + lexeme + "'", startLine, startColumn);
        return;
    }

    if (overflow) {
        reportError("десятичное число выходит за пределы 32-битного диапазона '" + lexeme + "'", startLine, startColumn);
        return;
    }

    addToken(TokenType::DECIMAL_INTEGER, lexeme, startLine, startColumn);
}

void Lexer::readHexNumber() {
    int startLine = line, startColumn = column;
    string lexeme;
    lexeme += advance();
    unsigned long long value = 0;
    bool valid = false;
    bool overflow = false;

    while (isalnum(static_cast<unsigned char>(current())) || current() == '_') {
        char c = advance();
        lexeme += c;
        int digit = hexValue(c);
        if (digit < 0) {
            valid = false;
            while (isalnum(static_cast<unsigned char>(current())) || current() == '_')
                lexeme += advance();
            reportError("неверный формат шестнадцатеричного числа '" + lexeme + "'", startLine, startColumn);
            return;
        }
        valid = true;
        if (value > (2147483647ULL - static_cast<unsigned long long>(digit)) / 16ULL)
            overflow = true;
        else if (!overflow)
            value = value * 16ULL + static_cast<unsigned long long>(digit);
    }

    if (!valid) {
        reportError("после '$' ожидаются шестнадцатеричные цифры", startLine, startColumn);
        return;
    }
    if (overflow) {
        reportError("шестнадцатеричное число выходит за пределы 32-битного диапазона '" + lexeme + "'", startLine, startColumn);
        return;
    }
    addToken(TokenType::HEX_INTEGER, lexeme, startLine, startColumn);
}

void Lexer::readString() {
    int startLine = line, startColumn = column;
    string lexeme;
    lexeme += advance();

    while (current() != '\0' && current() != '\n') {
        char c = advance();
        lexeme += c;
        if (c == '\'') {
            if (current() == '\'') {
                lexeme += advance();
            } else {
                addToken(TokenType::STRING_LITERAL, lexeme, startLine, startColumn);
                return;
            }
        }
    }

    reportError("незакрытый строковый литерал", startLine, startColumn);
}

void Lexer::readComment(bool keepComments) {
    int startLine = line;
    int startColumn = column;
    string lexeme;

    lexeme += advance();
    while (current() != '\0' && current() != '}') {
        const char c = advance();
        if (keepComments) lexeme += c;
    }

    if (current() == '\0') {
        reportError(
            "незакрытый комментарий",
            startLine,
            startColumn
        );
        return;
    }

    lexeme += advance();

    if (keepComments) addToken(TokenType::COMMENT, lexeme, startLine, startColumn);
}

bool Lexer::analyze(bool keepComments) {
    while (current() != '\0') {
        skipWhitespace();
        if (current() == '\0') break;

        int startLine = line, startColumn = column;
        char c = current();

        if (c == '{') {
            readComment(keepComments);
            if (storageError) return false;
            continue;
        }


        if (isalpha(static_cast<unsigned char>(c)) || c == '_') {
            readIdentifierOrKeyword();
            if (storageError) return false;
            continue;
        }

        if (isdigit(static_cast<unsigned char>(c))) {
            readNumber();
            if (storageError) return false;
            continue;
        }

        if (c == '$') {
            readHexNumber();
            if (storageError) return false;
            continue;
        }

        if (c == '\'') {
            readString();
            if (storageError) return false;
            continue;
        }

        if (c == ':' && peek() == '=') {
            string op;
            op += advance();
            op += advance();
            addToken(TokenType::ASSIGN, op, startLine, startColumn);
            if (storageError) return false;
            continue;
        }

        TokenType type;
        bool recognized = true;
        switch (c) {
            case ':': type = TokenType::COLON; break;
            case ';': type = TokenType::SEMICOLON; break;
            case ',': type = TokenType::COMMA; break;
            case '.': type = TokenType::DOT; break;
            case '(': type = TokenType::LEFT_PAREN; break;
            case ')': type = TokenType::RIGHT_PAREN; break;
            case '^': type = TokenType::CARET; break;
            case '@': type = TokenType::AT; break;
            case '+': type = TokenType::PLUS; break;
            case '-': type = TokenType::MINUS; break;
            case '*': type = TokenType::STAR; break;
            case '/': type = TokenType::SLASH; break;
            case '=': type = TokenType::EQUAL; break;
            case '<':
                advance();
                if (current() == '=') {
                    advance(); addToken(TokenType::LESS_EQUAL, "<=", startLine, startColumn);
                } else if (current() == '>') {
                    advance(); addToken(TokenType::NOT_EQUAL, "<>", startLine, startColumn);
                } else {
                    addToken(TokenType::LESS, "<", startLine, startColumn);
                }
                if (storageError) return false;
                continue;
            case '>':
                advance();
                if (current() == '=') {
                    advance(); addToken(TokenType::GREATER_EQUAL, ">=", startLine, startColumn);
                } else {
                    addToken(TokenType::GREATER, ">", startLine, startColumn);
                }
                if (storageError) return false;
                continue;
            default: recognized = false; type = TokenType::END_OF_FILE; break;
        }

        if (!recognized) {
            reportError(string("недопустимый символ '") + c + "'", startLine, startColumn);
            advance();
        } else {
            string lexeme(1, advance());
            addToken(type, lexeme, startLine, startColumn);
            if (storageError) return false;
        }
    }

    if (!storageError)
        addToken(TokenType::END_OF_FILE, "EOF", line, column);
    return !hasError;
}

const TokenStorage& Lexer::getTokens() const { return tokens; }
bool Lexer::failed() const { return hasError; }

const char* tokenTypeName(TokenType type) {
    switch (type) {
        case TokenType::PROGRAM: return "PROGRAM";
        case TokenType::VAR: return "VAR";
        case TokenType::BEGIN_KW: return "BEGIN";
        case TokenType::END_KW: return "END";
        case TokenType::INTEGER_TYPE: return "INTEGER_TYPE";
        case TokenType::REAL_TYPE: return "REAL_TYPE";
        case TokenType::BOOLEAN_TYPE: return "BOOLEAN_TYPE";
        case TokenType::CHAR_TYPE: return "CHAR_TYPE";
        case TokenType::STRING_TYPE: return "STRING_TYPE";
        case TokenType::CONST: return "CONST";
        case TokenType::TYPE: return "TYPE";
        case TokenType::PROCEDURE: return "PROCEDURE";
        case TokenType::FUNCTION: return "FUNCTION";
        case TokenType::IF: return "IF";
        case TokenType::THEN: return "THEN";
        case TokenType::ELSE: return "ELSE";
        case TokenType::WHILE: return "WHILE";
        case TokenType::DO: return "DO";
        case TokenType::FOR: return "FOR";
        case TokenType::TO: return "TO";
        case TokenType::DOWNTO: return "DOWNTO";
        case TokenType::REPEAT: return "REPEAT";
        case TokenType::UNTIL: return "UNTIL";
        case TokenType::ARRAY: return "ARRAY";
        case TokenType::OF: return "OF";
        case TokenType::RECORD: return "RECORD";
        case TokenType::NOT: return "NOT";
        case TokenType::AND: return "AND";
        case TokenType::OR: return "OR";
        case TokenType::IDENTIFIER: return "IDENTIFIER";
        case TokenType::DECIMAL_INTEGER: return "DECIMAL_INTEGER";
        case TokenType::HEX_INTEGER: return "HEX_INTEGER";
        case TokenType::ASSIGN: return "ASSIGN";
        case TokenType::COLON: return "COLON";
        case TokenType::SEMICOLON: return "SEMICOLON";
        case TokenType::COMMA: return "COMMA";
        case TokenType::DOT: return "DOT";
        case TokenType::CARET: return "CARET";
        case TokenType::AT: return "AT";
        case TokenType::LEFT_PAREN: return "LEFT_PAREN";
        case TokenType::RIGHT_PAREN: return "RIGHT_PAREN";
        case TokenType::PLUS: return "PLUS";
        case TokenType::MINUS: return "MINUS";
        case TokenType::STAR: return "STAR";
        case TokenType::SLASH: return "SLASH";
        case TokenType::EQUAL: return "EQUAL";
        case TokenType::NOT_EQUAL: return "NOT_EQUAL";
        case TokenType::LESS: return "LESS";
        case TokenType::LESS_EQUAL: return "LESS_EQUAL";
        case TokenType::GREATER: return "GREATER";
        case TokenType::GREATER_EQUAL: return "GREATER_EQUAL";
        case TokenType::STRING_LITERAL: return "STRING_LITERAL";
        case TokenType::COMMENT: return "COMMENT";
        case TokenType::END_OF_FILE: return "EOF";
    }
    return "UNKNOWN";
}
