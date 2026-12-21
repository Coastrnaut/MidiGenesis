// MG-2134: the frozen checks Q1-Q8 of one planted song. Rules word for word: PROTOCOL.md in this folder.
// Standard C++ only, no product code. Two implementations of Q3-Q8 share only the plain data below:
//   first.cpp   the MG-1037 oracle reader, notes paired while walking the events
//   second.cpp  a reader of its own, notes paired from sorted start and end lists
#pragma once

#include <array>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace q18 {

struct Role { std::string name; int track = 0, channel = 0, low = 0, high = 127; bool drums = false; };  // channel 1-16
struct Section { std::string name; int firstBar = 1, lastBar = 1; };                                     // 1-based, inclusive

// The sealed song table. Nothing has a default: readTable refuses a table that leaves something out.
struct Table {
    double bpm = 0;
    int conductor = -1;                                    // track index
    std::set<int> expectedMeta;                            // meta types that Q3 accepts besides those that Q4 and Q3 name
    std::vector<Role> roles;
    std::set<int> drumNotes;
    std::vector<Section> sections;
    std::set<std::pair<std::string, std::string>> required;  // section, role
};
struct TableError : std::runtime_error { using std::runtime_error::runtime_error; };
Table readTable(const std::string& text);

// Verdicts of Q1..Q8 at index 0..7: a row holds when it has no fault. Reports never change a verdict.
struct Answer {
    std::array<std::vector<std::string>, 8> faults;
    std::vector<std::string> reports;
    void fail(int row, std::string why) { faults[static_cast<std::size_t>(row - 1)].push_back(std::move(why)); }
    bool holds(int row) const { return faults[static_cast<std::size_t>(row - 1)].empty(); }
    std::string bits() const {  // "11111111" for Q1..Q8
        std::string s;
        for (int row = 1; row <= 8; ++row) s += holds(row) ? '1' : '0';
        return s;
    }
};

inline constexpr int kBars = 32;  // the F16 form: 32 bars of 4/4 in four spans of 8 bars

void judgeFirst(const std::string& midi, const Table& table, Answer& out);   // fills Q3-Q8
void judgeSecond(const std::string& midi, const Table& table, Answer& out);  // fills Q3-Q8

}  // namespace q18
