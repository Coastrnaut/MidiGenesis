// Defect reporter (MG-836): one line per defect, exit 1 when any.
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {

void Reporter::defect(std::string file, int line, std::string text) {
    lines_.push_back("DEFECT " + file + ":" + std::to_string(line) + " " + text);
}

void Reporter::raw(std::string line) { lines_.push_back(std::move(line)); }

int Reporter::finish() const {
    for (const auto& l : lines_) std::cout << l << "\n";
    return lines_.empty() ? kExitOk : kExitDefects;
}

}  // namespace mg::repo_check
