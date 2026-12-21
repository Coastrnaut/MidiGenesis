// MG-2134: scoring of one song folder, shared by the program (main.cpp) and the planted songs (planted.cpp).
#pragma once

#include <filesystem>

#include "q18.h"

namespace q18 {

struct Scored {
    Answer first, second;  // Q1 and Q2 are the same in both
    bool agree() const { return first.bits() == second.bits(); }
};
Scored score(const std::filesystem::path& folder);
std::string verdict(const Scored& s);  // the last line of the answer: the eight verdicts, or no score when the two differ

std::vector<std::vector<std::string>> rowsOf(const std::string& text);  // tab-separated lines, empty lines left out
int plantedMode(const std::filesystem::path& work);

}  // namespace q18
