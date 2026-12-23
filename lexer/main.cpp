#include "Lexer.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;
void printTokenTable(ostream& output, const TokenStorage& tokens) {
    output << "Категория\tЛексема\t\tСтрока\tСтолбец\n";
    output << "------------------------------------------------------\n";

    for (size_t i = 0; i < tokens.size(); ++i) {
        const Token& token = tokens[i];

        output << tokenTypeName(token.type) << "\t"
            << token.lexeme << "\t\t"
            << token.line << "\t"
            << token.column << "\n";
    }
}
int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Использование: PascalLexer <имя_файла.pas>\n";
        return 1;
    }

    ifstream input(argv[1]);
    if (!input.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << argv[1] << "\n";
        return 1;
    }

    ostringstream buffer;
    buffer << input.rdbuf();

    Lexer lexer(buffer.str());
    bool success = lexer.analyze(true);

    const TokenStorage& tokens = lexer.getTokens();
    printTokenTable(cout, tokens);
    ofstream output("tokens.txt");

    if (!output.is_open()) {
        cerr << "Ошибка: не удалось создать файл tokens.txt\n";
        return 1;
    }

    printTokenTable(output, tokens);

    output.close();

    if (!output) {
        cerr << "Ошибка при записи файла tokens.txt\n";
        return 1;
    }

    cout << "\nТаблица токенов сохранена в файл tokens.txt\n";

    return success ? 0 : 2;
}
