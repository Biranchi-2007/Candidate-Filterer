#pragma once
#include <string>
#include <unordered_set>
#include <vector>
#include "Types.h"

namespace cf {

// All business rules live here. Unique key = normalized CI/DTID (never Name).
class Analyzer {
public:
    // Throw std::runtime_error when required columns are missing.
    void setCandidates(const Table& t);   // expects CI/DTID, Name, Email, InstitutionName, TCS Location
    void setColleges(const Table& t);     // first column (header row optional)

    bool hasCandidates() const { return hasCandidates_; }
    bool hasColleges() const { return hasColleges_; }
    const std::vector<std::string>& collegeNames() const { return collegeNames_; }   // for the dropdown

    Summary summary() const;                                    // needs both files
    CollegeReport collegeReport(const std::string& college) const;

    static bool isBbsr(const std::string& location);           // == "TCS BBSR" (trim, case-insens.)

private:
    bool isOdisha(const Candidate& c) const;

    std::vector<Candidate> candidates_;                         // unique by CI/DTID (first row wins)
    std::unordered_set<std::string> odishaKeys_;                // normKey of college names
    std::vector<std::string> collegeNames_;
    bool hasCandidates_ = false, hasColleges_ = false;
};

}  // namespace cf
