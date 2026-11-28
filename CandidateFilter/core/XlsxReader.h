#pragma once
#include <string>
#include "Types.h"

namespace cf {
// Reads the first worksheet of an .xlsx given as raw bytes. Throws std::runtime_error.
Table readXlsx(const std::string& bytes);
}
