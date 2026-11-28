#pragma once
#include <filesystem>
#include <string>
#include "Types.h"

namespace cf {
Table parseCsv(const std::string& text);                     // handles BOM, quotes, CRLF
Table readTable(const std::filesystem::path& file);          // .csv or .xlsx; throws std::runtime_error
}
