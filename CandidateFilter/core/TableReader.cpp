#include "TableReader.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "TextUtil.h"
#include "XlsxReader.h"

namespace cf {

Table parseCsv(const std::string& in) {
    size_t i = 0;
    if (in.size() >= 3 && (unsigned char)in[0] == 0xEF && (unsigned char)in[1] == 0xBB && (unsigned char)in[2] == 0xBF) i = 3;

    Table t;
    std::vector<std::string> row;
    std::string cell;
    bool quoted = false, any = false;

    auto endCell = [&] { row.push_back(cell); cell.clear(); };
    auto endRow = [&] {
        endCell();
        bool empty = true;
        for (auto& c : row) if (!trim(c).empty()) { empty = false; break; }
        if (!empty) t.push_back(std::move(row));
        row.clear(); any = false;
    };

    for (; i < in.size(); ++i) {
        char c = in[i];
        if (quoted) {
            if (c == '"') {
                if (i + 1 < in.size() && in[i + 1] == '"') { cell.push_back('"'); ++i; }
                else quoted = false;
            } else cell.push_back(c);
        } else if (c == '"') { quoted = true; any = true; }
        else if (c == ',') { endCell(); any = true; }
        else if (c == '\r') { /* ignore */ }
        else if (c == '\n') { endRow(); }
        else { cell.push_back(c); any = true; }
    }
    if (any || !cell.empty() || !row.empty()) endRow();
    return t;
}

Table readTable(const std::filesystem::path& file) {
    std::ifstream f(file, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open file: " + file.u8string());
    std::stringstream ss;
    ss << f.rdbuf();
    const std::string bytes = ss.str();

    const std::string ext = toLower(file.extension().u8string());
    if (ext == ".csv") return parseCsv(bytes);
    if (ext == ".xlsx") return readXlsx(bytes);
    throw std::runtime_error("Unsupported file type (use .csv or .xlsx): " + file.u8string());
}

}  // namespace cf
