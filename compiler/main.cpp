#include "ast.h"
#include "source_file.hpp"
#include <filesystem>
#include <iostream>
#include <string_view>
#include <system_error>

int main(int argc, char* argv[]) {
    if (argc != 4 || std::string_view(argv[2]) != "-o" || argv[3][0] == '\0') {
        std::cerr << "Использование: pascalc <файл.pas> -o <файл.asm>\n";
        return 1;
    }

    pascal::parser::Result result;
    const int status = pascal::parser::parseSourceFile(argv[1], result);
    if (status != 0) return status;

    std::error_code error;
    if (std::filesystem::equivalent(argv[1], argv[3], error)) {
        std::cerr << "Входной и выходной файлы совпадают: " << argv[1] << '\n';
        return 1;
    }
    if (!generate(result, argv[3])) return 4;
    return 0;
}
