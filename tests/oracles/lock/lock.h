// Independent locked-material and edit-cost oracle (MG-1102, O2/O3 of the Round 8 research hand-off rev10, cases S-6).
// Standard C++20 only. It reads files through the independent SMF reader and note-tuple layer of MG-1037
// (tests/oracles/fileformat/smf.h, tuples.h) and the oracle family's own JSON reader; it never links, includes or
// copies product code (PROTOCOL.md, governance.oracle_independence).
#pragma once

#include <stdexcept>
#include <string>

#include "../metric_family/json.h"

namespace lockor {

// Case refusal (exit 5) and I/O failure on the base or the cases file (exit 3).
struct CaseError : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct IoError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct ScoreArgs {
    std::string base;
    std::string output;  // empty: no output (ruling 3)
    std::string cases;
    std::string id;
    std::string theoryNotes;  // empty: not written
    std::string plant;        // test only: lifo | overlap | set | reduce | index
};

// Scores one case; returns the canonical result text (mg.oracle.lock.result/1).
std::string score(const ScoreArgs& a);

// Compares a result with a case's expected values (or its planted value); prints MATCH/MISMATCH lines and the summary
// line; returns the number of mismatches. theoryResult, when given, supplies the "key" field from mg_oracle_theory.
int compare(const std::string& resultPath, const std::string& casesPath, const std::string& id, bool planted,
            const std::string& theoryResult);

// Canonical compact JSON with object keys sorted (comparison form).
std::string canonical(const oracle::JValue& v);

}  // namespace lockor
