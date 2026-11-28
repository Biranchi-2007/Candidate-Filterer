#pragma once
#include <cctype>
#include <string>

namespace cf {

inline std::string trim(const std::string& s) {
    auto issp = [](unsigned char c) { return std::isspace(c) != 0; };
    std::string r = s;
    const std::string nb = "\xC2\xA0";                    // UTF-8 non-breaking space
    for (bool changed = true; changed;) {
        changed = false;
        size_t b = 0, e = r.size();
        while (b < e && issp((unsigned char)r[b])) ++b;
        while (e > b && issp((unsigned char)r[e - 1])) --e;
        if (b > 0 || e < r.size()) { r = r.substr(b, e - b); changed = true; }
        if (r.compare(0, 2, nb) == 0 && r.size() >= 2) { r.erase(0, 2); changed = true; }
        if (r.size() >= 2 && r.compare(r.size() - 2, 2, nb) == 0) { r.erase(r.size() - 2); changed = true; }
    }
    return r;
}

inline std::string toLower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);   // ASCII-safe on UTF-8
    return s;
}

// trim + collapse inner whitespace + lowercase: used for every comparison
inline std::string normKey(const std::string& s) {
    std::string t = trim(s), out;
    bool sp = false;
    for (unsigned char c : t) {
        if (std::isspace(c)) { sp = true; continue; }
        if (sp && !out.empty()) out.push_back(' ');
        sp = false;
        out.push_back((char)c);
    }
    return toLower(out);
}

// header matching: lowercase letters/digits only ("CI/DTID" -> "cidtid")
inline std::string compactKey(const std::string& s) {
    std::string out;
    for (unsigned char c : s) if (std::isalnum(c)) out.push_back((char)std::tolower(c));
    return out;
}

}  // namespace cf
