#include "Analyzer.h"
#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include "TextUtil.h"

namespace cf {

static std::string cell(const std::vector<std::string>& r, size_t i) {
    return i < r.size() ? trim(r[i]) : std::string();
}

void Analyzer::setCandidates(const Table& t) {
    if (t.empty()) throw std::runtime_error("Candidate file is empty");

    const char* want[5] = {"cidtid", "name", "email", "institutionname", "tcslocation"};
    const char* label[5] = {"CI/DTID", "Name", "Email", "InstitutionName", "TCS Location"};
    size_t idx[5];
    std::string missing;
    for (int k = 0; k < 5; ++k) {
        auto it = std::find_if(t[0].begin(), t[0].end(), [&](const std::string& h) { return compactKey(h) == want[k]; });
        if (it == t[0].end()) missing += std::string(missing.empty() ? "" : ", ") + label[k];
        else idx[k] = (size_t)(it - t[0].begin());
    }
    if (!missing.empty()) throw std::runtime_error("Candidate file is missing column(s): " + missing);

    std::vector<Candidate> out;
    std::unordered_set<std::string> seen;
    for (size_t r = 1; r < t.size(); ++r) {
        Candidate c{cell(t[r], idx[0]), cell(t[r], idx[1]), cell(t[r], idx[2]), cell(t[r], idx[3]), cell(t[r], idx[4])};
        std::string key = normKey(c.id);
        if (key.empty() || !seen.insert(key).second) continue;     // skip blank / duplicate CI/DTID
        out.push_back(std::move(c));
    }
    candidates_ = std::move(out);
    hasCandidates_ = true;
}

void Analyzer::setColleges(const Table& t) {
    if (t.empty()) throw std::runtime_error("College list is empty");
    static const std::unordered_set<std::string> headers = {
        "college", "collegename", "colleges", "institution", "institutionname", "name", "university", "odishacollege", "odishacolleges"};
    size_t start = headers.count(compactKey(cell(t[0], 0))) ? 1 : 0;

    std::unordered_set<std::string> keys;
    std::vector<std::string> names;
    for (size_t r = start; r < t.size(); ++r) {
        std::string n = cell(t[r], 0), k = normKey(n);
        if (!k.empty() && keys.insert(k).second) names.push_back(n);
    }
    if (names.empty()) throw std::runtime_error("College list has no entries");
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) { return normKey(a) < normKey(b); });
    odishaKeys_ = std::move(keys);
    collegeNames_ = std::move(names);
    hasColleges_ = true;
}

bool Analyzer::isBbsr(const std::string& loc) { return normKey(loc) == "tcs bbsr"; }

bool Analyzer::isOdisha(const Candidate& c) const { return odishaKeys_.count(normKey(c.institution)) > 0; }

Summary Analyzer::summary() const {
    Summary s;
    s.total = candidates_.size();                                  // already unique by CI/DTID
    for (const auto& c : candidates_) {
        if (!isOdisha(c)) continue;
        ++s.odisha;
        (isBbsr(c.location) ? s.odishaBbsr : s.odishaNonBbsr)++;
    }
    return s;
}

CollegeReport Analyzer::collegeReport(const std::string& college) const {
    CollegeReport rep;
    const std::string key = normKey(college);
    for (const auto& c : candidates_) {
        if (normKey(c.institution) != key) continue;
        rep.all.push_back(c);
        if (!isBbsr(c.location)) rep.nonBbsrRows.push_back(c);
    }
    rep.total = rep.all.size();
    rep.nonBbsr = rep.nonBbsrRows.size();
    return rep;
}

}  // namespace cf
