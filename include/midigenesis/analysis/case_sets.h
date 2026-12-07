#pragma once
// MG-929 (Round 7 G5b): the frozen experiment case sets regenerated in the core, ported from make_cases() of
// scripts/experiments/e06/analysis.py (seed "20261203|E06": per condition and principal the songs shuffled, then one
// randrange(2**31) rank per case) and scripts/experiments/e60/analysis.py (per workspace, five cases of each class in
// the order of random.Random("20261203|<song>").shuffle). `compare` is Python `!=` on the values, with the differing
// entries named by case id. Qt-free, no I/O, deterministic.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::analysis::casesets {

Json e06Cases();  // == e06 make_cases()
Json e60Cases();  // == e60 make_cases()

struct Comparison {
    bool matches = false;
    std::size_t compared = 0;               // cases of the regenerated set
    std::vector<std::string> differing;     // "changed <case>", "missing <case>", "extra <case>", "field <name>"
};

// `frozen` is the committed set, `regenerated` the core's. Cases are matched by their "case" id.
Comparison compare(const Json& frozen, const Json& regenerated);

}  // namespace mg::analysis::casesets
