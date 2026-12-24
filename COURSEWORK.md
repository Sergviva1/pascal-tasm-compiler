# Защита: синтаксический и семантический анализатор, вариант 10

Исходная версия: main, 8079e92. В этой копии дополнены тесты и их регистрация, реализация анализатора и общие заголовки не изменены. Прежние лабораторные тесты оставлены для регрессии. Все команды — из распакованного каталога проекта. C++17, CMake 3.16+, Linux. Входы и эталоны — UTF-8.

```sh
cmake -S . -B build
cmake --build build -j 4
(cd build && ctest -R '^parser\.' --output-on-failure)
(cd build && ctest --output-on-failure)
./build/parser/parser_lab4_tests T2 build/T2.txt
./build/parser/parser_cli parser/tests/lab4/T2.pas
./build/parser/parser_cli parser/tests/coursework/Nested.pas
./build/parser/parser_cli parser/tests/coursework/Missing.pas
echo $?  # 3
./build/compiler/pascalc parser/tests/lab4/T2.pas -o build/T2.asm
```

45 записей parser.*: 16 автономных основных примеров, 23 отдельных запуска CLI, четыре прежние группы, группа syntax (33 запуска CLI) и автономная группа contract (семь искусственных потоков). Всего в проекте 66 записей CTest. Сборка и выполнение ASM в набор не входят.

## Как читать результаты

В `parser/tests/<набор>/` лежат входы, в `expected` — эталоны, в `parser/results/<набор>/` — отдельно снятый вывод. `tests/run.cmake` сравнивает код и оба потока. `parser/tests/coursework/syntax.tsv` содержит три разделённых табуляцией поля: имя, точный исходный текст без перевода строки, ожидаемая диагностика. Пустое второе поле — файл нулевой длины. `syntax.cmake` создаёт эти файлы в каталоге сборки и проверяет код 3, пустой stdout и точный stderr. `contract.cpp` вызывает parse без лексера и проверяет также сброс Result. В `lab4/tests.cpp` проверка checkCombined проверяет индексы T2, которых не видно в текстовом дереве. Для просмотра всех сообщений: `(cd build && ctest -V -R '^parser\.coursework\.(syntax|contract)$')`.

## Карта проверок

Номера строк относятся к parser/parser.cpp. L1…L4 — каталоги lab1…lab4, extra и boundaries — группы в соответствующих tests.cpp. Номера случаев L4 extra относятся к rejects(int). Тесты extra местами проверяют ключевые подстроки и координаты, а не весь текст.

| Где | Условие | Примеры |
|---|---|---|
| 96–114, 701–715 | начало, имя, разделитель, точка, EOF и исчерпание потока | Random; syntax: empty, name, header, period, trailing; contract |
| 116–158 | неизвестное имя, видимость, повтор, ёмкость | L2/T3, L4/T3, L1/T3, L1 boundaries, L4 extra 1, 8, 9 и checkProcedureLimit |
| 160–192 | имя, знак равенства, литерал, разделитель | syntax: constName, equal, constValue, constEnd; Relations |
| 194–276 | имена и типы, параметры и заголовки процедур | syntax: varName, colon, varEnd, type, pointer, procName, formal, formalEnd, procHead, procEnd |
| 278–320 | начало/конец блока, оператор, разделители, лимит | While; syntax: block, separator, statement, beforeElse; contract; L1 boundaries, L3 extra |
| 322–340 | тип условия, then и привязка else | L3/T4, syntax: then, Nested, L3 extra |
| 342–383 | вид имени, количество и типы аргументов, закрывающая скобка | L4/T4, L4 extra 2–4, 13; syntax: callEnd |
| 385–428 | разыменование, константа, скобки вызова, присваивание, тип | L4 extra 6, 7, 12, 14; L3/T3, L2/T4; syntax: assign |
| 430–473 | предел массива, типы операций, глубина | L2 extra: limits, invalidAssignment; L3 extra: true < 5 |
| 475–589 | цепочка сравнений, порядок и приоритет операций | syntax: chain, slash, term; Relations, L2/T1, L2/T2, L3 extra |
| 591–650 | скобки, адрес, отсутствие выражения, процедура вместо значения | Missing; syntax: paren, address, expression; L4 extra 5, 10 |
| 652–696 | повреждённые литералы, выход за диапазон | contract, L1 boundaries, L3 extra; syntax: range; L4/Hex |

Покрытие строк не доказывает проверку всех путей. Для повторного замера GCC используйте отдельный пустой каталог сборки:

```sh
cmake -S . -B cov -DCMAKE_CXX_FLAGS='--coverage -O0'
cmake --build cov -j 4
(cd cov && ctest -R '^parser\.' && gcov parser/CMakeFiles/pascal_parser.dir/parser.cpp.o)
```
