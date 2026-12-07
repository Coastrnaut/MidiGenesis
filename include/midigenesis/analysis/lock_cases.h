#pragma once
// MG-922 (Round 7 G4): the frozen lock and stale-base case sets of the experiment pipeline, drawn in C++ with the
// CPython random.Random port (midigenesis/analysis/py_random.h), byte-equal to the Python they replace:
//  - e06Cases(): scripts/experiments/e06 make_cases() (990 pairs; per condition and principal a fixed number of pairs,
//    songs in a seeded order from random.Random("20261203|E06"), rank = randrange(2**31));
//  - e60Cases(): scripts/experiments/e60 make_cases() (8 workspaces x 3 classes x 5 cases, class order shuffled per
//    workspace with random.Random("20261203|<song>"), note_rank = 3 * i).
// casesSha256() is the sha256 of the canonical compact dump (sorted keys, shortest round-trip numbers) of a case document.
// Qt-free, offline, reads no file.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::analysis {

inline constexpr const char* kLockCasesSchema = "mg.lock_cases/1";
inline constexpr long long kLockCasesSeed = 20261203;

Json e06Cases();
// songIds empty: the frozen eight workspaces main-01, 04, ..., 22; perClass 0: the frozen 5.
Json e60Cases(const std::vector<std::string>& songIds = {}, int perClass = 0);
std::string casesSha256(const Json& cases);

}  // namespace mg::analysis
