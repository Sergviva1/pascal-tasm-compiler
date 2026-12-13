# Компилятор Pascal для Intel 8086

Компилятор учебного подмножества Pascal для TASM/DOS. Компоненты запускаются отдельно.

| Каталог | Назначение |
|---|---|
| `lexer/` | Лексер и утилита `lexer_cli`. |
| `parser/` | [Парсер ЛР № 3](parser/README.md): типизированное AST, константы, сравнения и условные операторы. |
| `codegen/` | Генератор ASM для AST v1 и пример `codegen_demo`. |
| `shared/` | Общие типы обмена. |
| `docs/` | [РБНФ](docs/grammar.ebnf), [диалект](docs/language.md) и [интерфейсы](docs/interfaces.md). |

## Сборка и проверка

Требуются C++17 и CMake 3.16+. DOSBox и TASM для тестов C++ не нужны.

```sh
cmake -S . -B build
cmake --build build
(cd build && ctest --output-on-failure)
```
