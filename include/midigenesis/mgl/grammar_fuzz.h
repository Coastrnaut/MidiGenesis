#pragma once
// Grammar-based sentence generator and fuzz harness (MG-726, R6-167). Contract:
// specs/726-mg-726-grammar-based-sentence-generator-and-fuzz-harnes/contracts/grammar-fuzz.md.
// Derives MGL sentences from the published MG-724 production table with Purdom-style coverage guidance (every
// production and every alternative at least k times; least-visited branch first, seeded ties; uniform choice as the
// ablation), honours the table's once/once_per_document limits, bounds depth and size and fills token classes from
// plausible per-slot pools. Invalid-by-construction cases come from 10 grammar-level mutation classes, each labelled
// with the expected diagnostic code (prefix) and line range. Every case runs through the MG-166 bounded-failure check
// (checkInput) and a diagnostic pass (parse, semantic preview, lint, compile) that checks the labels; valid cases are
// re-checked for stability under rerun and whitespace and comment perturbation. Deterministic for a seed (timings are
// kept apart). Part of mg_core: no Qt, no I/O, no threads.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/robustness.h"

namespace mg::mgl {

inline constexpr const char* kGrammarFuzzSchema = "midigenesis.mgl.grammar_fuzz.v1";
inline constexpr std::uint64_t kGrammarFuzzDefaultSeed = 20261203;

// One generated case.
struct FuzzCase {
    std::size_t index = 0;
    std::string mode;                       // valid | invalid
    std::string mutationClass;              // "" for valid cases
    std::string production;                 // the derived (or host) production
    std::string text;                       // the whole MGL text (context with the sentence)
    std::vector<std::string> alternatives;  // alternative ids used, in derivation order
    std::vector<std::string> productions;   // productions expanded, in derivation order
    std::string expectedCode;               // invalid: code or code prefix (ending in '.')
    int expectedLineFrom = 0;               // invalid: expected line range of the diagnostic
    int expectedLineTo = 0;
    int sentenceLine = 0;                   // line of the sentence in the text
};

struct GrammarFuzzOptions {
    std::uint64_t seed = kGrammarFuzzDefaultSeed;
    int k = 50;                       // every production and alternative at least k times; invalid cases per class
    std::string mode = "coverage";    // coverage | uniform (ablation)
    bool valid = true;                // run the valid-by-construction cases
    bool invalid = true;              // run the 10 mutation classes
    bool stability = true;            // rerun and perturbation checks on valid cases
    int maxDepth = 6;                 // production nesting below the derived production
    std::size_t maxBytes = 4096;      // sentence size limit
    std::size_t maxCases = 20000;     // valid-case cap
    double caseSoftSeconds = 2.0;     // per-case soft budget (recorded as slow); the MG-166 caseSeconds is the hard cap
    FuzzOptions robustness;           // MG-166 bounds (caseSeconds 10, maxNotes 20000, diagnostic size)
    const std::vector<GrammarProduction>* productions = nullptr;  // null = grammarProductions()
    // Test-only fault plant: called inside the guarded parse stage of every case; an exception it throws is reported
    // as an `exception` finding in stage `parse`. Empty in every product use.
    std::function<void(const FuzzCase&)> parseFaultHook;
};

struct GrammarFuzzFinding {
    std::string kind;   // exception | timeout | unbounded | unsanitized | roundtrip | expectation | stability | disagreement
    std::string stage;  // lex | parse | format | schema | preview | semantic | lint | compile | transaction | all | label
    std::size_t caseIndex = 0;
    std::string detail;
    // MG-1407: the fault's identity, apart from the case number and the seed: code = "mgl.fuzz.<kind>" (from the kind
    // only); name = the offending item (the diagnostic code for unsanitized and disagreement, the mutation class for
    // expectation, the variant for stability, the case's production for exception, timeout, unbounded and roundtrip,
    // "harness" for a whole-run harness exception). Contract:
    // specs/1407-mg-1407-mgl-plan-and-diagnostics-musician-persist-part-2/contracts/finding-identity.md.
    std::string code;
    std::string name;
};

struct GrammarFuzzCaseRecord {
    std::size_t index = 0;
    std::string mode, mutationClass, production;
    std::size_t bytes = 0;
    std::string sha256;
    std::string expected;
    std::vector<std::string> codes;  // "<code>@<locator>", sorted; locator s+N (sentence line + N), bN (line N before), -
    double seconds = 0;              // all stages (kept out of the deterministic report)
};

struct GrammarFuzzReport {
    std::uint64_t seed = 0;
    int k = 0;
    std::string mode;
    std::vector<FuzzCase> cases;
    std::vector<GrammarFuzzCaseRecord> records;
    std::vector<GrammarFuzzFinding> findings;
    std::map<std::string, int> productionCounts;   // valid cases; every production of the table listed
    std::map<std::string, int> alternativeCounts;  // valid cases; every alternative id listed
    std::map<std::string, int> classCounts;        // invalid cases per mutation class
    std::map<std::string, int> labelHits;          // invalid cases whose label was met, per class
    std::vector<std::string> unreachable;          // productions that could not be derived (expansion always failed)
    double softSeconds = 2.0;

    double productionCoverage() const;   // share of productions with count >= k
    double alternativeCoverage() const;  // share of alternatives with count >= k
    std::vector<std::string> uncovered() const;  // productions and alternative ids below k
    std::size_t findingsOfKind(const std::string& kind) const;
    Json reportJson() const;   // deterministic, no timings
    Json timingsJson() const;  // {"cases": [{"index","bytes","seconds"}], "max_seconds", "slow"}
    std::string caseListText() const;  // "index\tmode\tclass\tproduction\tbytes\tsha256\n" per case
};

// token_deletion, wrong_keyword, swapped_items, unclosed_block, duplicate_singleton, out_of_range_number,
// undeclared_reference, bad_duration, bad_chord, excess_nesting.
const std::vector<std::string>& grammarMutationClasses();
// Alternative ids of a production: "<name>#<n>" for every branch of every alternation of its rhs, in pre-order.
std::vector<std::string> grammarAlternativeIds(const GrammarProduction& p);
// Host production of a mutation class for the label consistency check ("" for the token-level classes 1-4) and the
// codes the class expects (exact codes or prefixes ending in '.').
struct MutationLabel {
    std::string hostProduction;
    std::vector<std::string> codes;
};
MutationLabel grammarMutationLabel(const std::string& mutationClass);

// MG-1407: the sorted unique "code\tname" pairs of a report's findings (the same fault in two runs gives the same set).
std::vector<std::string> findingIdentities(const GrammarFuzzReport& report);

// Runs the campaign; never throws (stage exceptions are findings).
GrammarFuzzReport runGrammarFuzz(const GrammarFuzzOptions& options = {});

}  // namespace mg::mgl
