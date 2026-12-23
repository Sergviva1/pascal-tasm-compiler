#pragma once

#include "ast_v2.hpp"

const char* validate(const pascal::parser::Result& result);
bool generate(const pascal::parser::Result& result, const char* path);
