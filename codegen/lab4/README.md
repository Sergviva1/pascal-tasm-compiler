# Генератор кода, ЛР № 4 (вариант № 10)

Генератор Intel 8086 / DOS для типизированного AST синтаксического анализатора. Поддерживает integer, boolean, ^integer,
константы, процедуры с параметрами, вложенные процедуры, области видимости,
арифметику, логические операции, сравнения и if/else.

Сборка из корня репозитория (C++17):

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build --output-on-failure

Цель `codegen_lab4` запускает четыре автономных теста. В `tests/` хранятся
входные данные и ожидаемые результаты. Сгенерированные ASM-файлы остаются
в каталоге сборки.
В поставке генератора отдельно проверялись два положительных примера
в TASM 1.0 / TLINK 5.1 и DOSBox 0.74: зафиксированы значения x = 3 и x = 6.
CTest не запускает TASM или DOSBox; для повторения проверки их нужно установить отдельно.

## Взаимодействие с синтаксическим анализатором

Библиотека `pascal_codegen_lab4` не содержит `main`. Заголовок `ast.h`
объявляет `generate`, а типы AST берёт из общего `shared/ast_v2.hpp`.
Парсер использует те же определения.

    pascal::parser::Result result;
    pascal::parser::Diagnostic diagnostic;
    if (pascal::parser::parse(tokens, result, diagnostic))
        generate(result, "program.asm");

tokens — TokenStorage из лексического анализатора. Для непосредственного
обмена файл AST не требуется. Для автономных тестов и файлового обмена
доступны saveAST() и loadAST(): формат AST2 сохраняет индексы и поля
Result. Подробности — tests/expected.txt.

Сквозной запуск из корня проекта:

    ./build/compiler/pascalc parser/tests/lab4/T2.pas -o build/T2.asm

Старый демонстрационный модуль ЛР № 1 (`shared/ast_v1.hpp`, `pascal_codegen`,
`codegen_demo`) оставлен без изменений.
