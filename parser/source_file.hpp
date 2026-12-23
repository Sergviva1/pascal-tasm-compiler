#pragma once

#include "ast_v2.hpp"

namespace pascal::parser {

// Общий вход для CLI: 0 — успех, 1 — чтение, 2 — лексика, 3 — разбор.
int parseSourceFile(const char* path, Result& result);

}
