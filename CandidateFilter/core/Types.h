#pragma once
#include <string>
#include <vector>

namespace cf {

struct Candidate {
    std::string id, name, email, institution, location;   // UTF-8, trimmed original text
};

using Table = std::vector<std::vector<std::string>>;       // row-major, row 0 = header

struct Summary {
    size_t total = 0, odisha = 0, odishaBbsr = 0, odishaNonBbsr = 0;   // all unique CI/DTID
};

struct CollegeReport {
    size_t total = 0, nonBbsr = 0;                  // unique CI/DTID counts
    std::vector<Candidate> all, nonBbsrRows;        // full rows for the tables
};

}  // namespace cf
