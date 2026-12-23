#pragma once
#include "ast.h"

bool loadAST(const char* path, pascal::parser::Result& result);
bool saveAST(const char* path, const pascal::parser::Result& result);
