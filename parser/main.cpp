#include "parser.hpp"
#include "source_file.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Использование: parser_cli <файл.pas>\n";
        return 1;
    }
    pascal::parser::Result result;
    const int status = pascal::parser::parseSourceFile(argv[1], result);
    if (status != 0) return status;

    pascal::parser::printResult(std::cout, result);
    return 0;
}
