#include <fstream>
#include <iostream>
#include <string>
#include "ast.h"
#include "ast_loader.h"

using namespace std;
using namespace pascal::parser;

struct TestCase
{
    const char* inputPath;
    const char* outputPath;
    const char* expectedError;
};

int main(int argc, char* argv[])
{
    if (argc == 3)
    {
        Result result;
        return loadAST(argv[1], result) && generate(result, argv[2]) ? 0 : 1;
    }
    if (argc != 1)
    {
        cerr << "Usage: generator [input.ast output.asm]\n";
        return 1;
    }
    const TestCase tests[] = {
        {"tests/t1.ast", "TASM/program.asm", nullptr},
        {"tests/t2.ast", "TASM/t2.asm", nullptr},
        {"tests/t3.ast", "TASM/t3.asm", "cannot assign to a constant"},
        {"tests/t4.ast", "TASM/t4.asm", "argument type mismatch"}
    };

    ofstream results("results/results.txt");
    if (!results)
    {
        cerr << "Error: cannot create results/results.txt\n"
             << "Set the working directory to the Lab3 folder.\n";
        return 1;
    }

    bool allPassed = true;
    for (int i = 0; i < 4; ++i)
    {
        Result program;
        cout << "T" << i + 1 << ": ";
        results << "T" << i + 1 << ": ";

        if (!loadAST(tests[i].inputPath, program))
        {
            cout << "FAIL (cannot load input)\n";
            results << "FAIL (cannot load input)\n";
            allPassed = false;
            continue;
        }

        const char* error = validate(program);
        if (tests[i].expectedError == nullptr)
        {
            if (error != nullptr || !generate(program, tests[i].outputPath))
            {
                cout << "FAIL\n";
                results << "FAIL\n";
                allPassed = false;
                continue;
            }
            cout << "Created: " << tests[i].outputPath << '\n';
            results << "Created: " << tests[i].outputPath << '\n';
        }
        else if (error != nullptr &&
                 string(error) == tests[i].expectedError)
        {
            cout << "Expected error: " << error << '\n';
            results << "Expected error: " << error << '\n';
        }
        else
        {
            cout << "FAIL (unexpected validation result)\n";
            results << "FAIL (unexpected validation result)\n";
            allPassed = false;
        }
    }

    results.close();
    if (!allPassed)
        cout << "Some tests FAILED.\n";
    return allPassed ? 0 : 1;
}
