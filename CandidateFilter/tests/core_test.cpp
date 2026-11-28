#include <cassert>
#include <iostream>
#include "Analyzer.h"
#include "TableReader.h"
using namespace cf;
int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "sample_data";
    Analyzer a;
    a.setCandidates(readTable(dir + "/candidates.csv"));
    a.setColleges(readTable(dir + "/odisha_colleges.csv"));
    auto s = a.summary();
    assert(s.total == 11 && s.odisha == 6 && s.odishaBbsr == 3 && s.odishaNonBbsr == 3);
    auto r = a.collegeReport("KIIT");
    assert(r.total == 3 && r.nonBbsr == 2 && r.all.size() == 3 && r.nonBbsrRows.size() == 2);
    assert(a.collegeNames().size() == 4);
    auto t = parseCsv("a,\"b,\"\"x\"\"\"\r\n1,2\r\n\r\n");
    assert(t.size() == 2 && t[0][1] == "b,\"x\"");
    std::cout << "all tests passed\n";
}
