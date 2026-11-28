#include "XlsxReader.h"
#include <cctype>
#include <cstring>
#include <stdexcept>
#include <miniz.h>
#include <pugixml.hpp>

namespace cf {
namespace {

std::string extract(mz_zip_archive& z, const std::string& name) {
    size_t sz = 0;
    void* p = mz_zip_reader_extract_file_to_heap(&z, name.c_str(), &sz, 0);
    if (!p) return {};
    std::string s((const char*)p, sz);
    mz_free(p);
    return s;
}

std::string collectText(const pugi::xml_node& n) {      // <si>/<is>: <t> and rich-text <r><t>
    std::string out;
    for (auto ch : n.children()) {
        if (!std::strcmp(ch.name(), "t")) out += ch.text().get();
        else if (!std::strcmp(ch.name(), "r")) out += collectText(ch);
    }
    return out;
}

size_t colIndex(const char* ref) {                      // "C12" -> 2
    size_t c = 0;
    for (; *ref && std::isalpha((unsigned char)*ref); ++ref)
        c = c * 26 + (size_t)(std::toupper((unsigned char)*ref) - 'A' + 1);
    return c ? c - 1 : 0;
}

}  // namespace

Table readXlsx(const std::string& bytes) {
    mz_zip_archive z{};
    if (!mz_zip_reader_init_mem(&z, bytes.data(), bytes.size(), 0))
        throw std::runtime_error("Not a valid .xlsx file");
    struct Guard { mz_zip_archive* z; ~Guard() { mz_zip_reader_end(z); } } guard{&z};

    // first worksheet (lowest name, normally xl/worksheets/sheet1.xml)
    std::string sheetName;
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z); ++i) {
        char nm[512];
        mz_zip_reader_get_filename(&z, i, nm, sizeof nm);
        std::string s = nm;
        if (s.rfind("xl/worksheets/sheet", 0) == 0 && s.size() > 4 && s.compare(s.size() - 4, 4, ".xml") == 0)
            if (sheetName.empty() || s < sheetName) sheetName = s;
    }
    if (sheetName.empty()) throw std::runtime_error("No worksheet found in .xlsx");

    std::vector<std::string> shared;
    std::string ssXml = extract(z, "xl/sharedStrings.xml");
    if (!ssXml.empty()) {
        pugi::xml_document d;
        if (d.load_buffer(ssXml.data(), ssXml.size()))
            for (auto si : d.child("sst").children("si")) shared.push_back(collectText(si));
    }

    std::string xml = extract(z, sheetName);
    pugi::xml_document doc;
    if (!doc.load_buffer(xml.data(), xml.size())) throw std::runtime_error("Corrupt worksheet XML");

    Table t;
    for (auto row : doc.child("worksheet").child("sheetData").children("row")) {
        std::vector<std::string> r;
        for (auto c : row.children("c")) {
            size_t col = colIndex(c.attribute("r").value());
            if (r.size() <= col) r.resize(col + 1);
            const std::string type = c.attribute("t").value();
            std::string v;
            if (type == "s") {
                size_t idx = (size_t)c.child("v").text().as_ullong();
                if (idx < shared.size()) v = shared[idx];
            } else if (type == "inlineStr") v = collectText(c.child("is"));
            else v = c.child("v").text().get();
            r[col] = v;
        }
        bool empty = true;
        for (auto& s : r) if (!s.empty()) { empty = false; break; }
        if (!empty) t.push_back(std::move(r));
    }
    return t;
}

}  // namespace cf
