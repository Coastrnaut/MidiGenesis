// Subcommand table of mg_repo_check (MG-836). Each check registers itself from its own source file.
#include <algorithm>
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {
std::vector<Check>& table() {
    static std::vector<Check> t;  // function-local: safe during static initialisation of the check files
    return t;
}
std::vector<std::string>& duplicates() {
    static std::vector<std::string> d;
    return d;
}
}  // namespace

bool registerCheck(Check check) {
    auto& t = table();
    for (const auto& c : t) {
        if (c.name == check.name) {
            duplicates().push_back(check.name);
            return false;
        }
    }
    auto pos = std::lower_bound(t.begin(), t.end(), check.name,
                                [](const Check& c, const std::string& n) { return c.name < n; });
    t.insert(pos, std::move(check));
    return true;
}

const std::vector<Check>& checks() { return table(); }

const Check* findCheck(std::string_view name) {
    for (const auto& c : table())
        if (c.name == name) return &c;
    return nullptr;
}

std::vector<std::string> duplicateNames() { return duplicates(); }

void Cases::expect(std::string_view name, bool ok, std::string_view reason) {
    ++total_;
    if (!ok) {
        ++failed_;
        std::cout << "FAIL " << prefix_ << "/" << name << ": " << (reason.empty() ? "expectation not met" : reason)
                  << "\n";
    }
}

}  // namespace mg::repo_check
