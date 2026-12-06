#pragma once
// MGL formatter idempotence and parse-format round-trip property suite (MG-734, R6-168). Contract:
// specs/734-mg-734-formatter-idempotence-and-parse-format-round-tri/contracts/roundtrip-check.md.
// For every valid input x (d = parse(x), f = format(d)) five properties are checked:
//   P1 format(parse(f)) == f byte for byte (idempotence);
//   P2 parse(f) equals d as AST (canonical AST JSON, source locations ignored);
//   P3 compile(parse(f)) gives the same SMF sha256 as compile(d) for the same seed and limits;
//   P4 format(fromJson(toJson(d))) == f (text -> JSON -> text gives the canonical text);
//   P5 a fixed transaction patch (adjust_track program 5 on the first track) applied to the project of d and to the
//      project of parse(f) gives the same formatted plan (patch-then-format equals format-then-patch).
// Inputs that do not load are counted as invalid; properties that do not apply are skipped with a reason. A failure is
// shrunk by greedy delta debugging over the canonical AST JSON to a 1-minimal document that still fails the same
// property. The formatter is a hook so a test can plant a bug; product code always uses formatText. Part of mg_core:
// no Qt, no I/O, no threads.
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/format.h"

namespace mg::mgl {

inline constexpr const char* kRoundtripReportSchema = "midigenesis.mgl.roundtrip.v1";
inline constexpr int kRoundtripProperties = 5;

struct RoundtripOptions {
    std::uint64_t compileSeed = 1;
    std::uint64_t fuzzSeed = 20261203;   // MG-726 default seed
    std::size_t fuzzSentences = 5000;    // generated valid sentences
    std::size_t maxNotes = 20000;        // compile note limit (P3, P5)
    std::function<FormatResult(const Document&)> formatter;  // empty = formatText; tests may plant a bug here
    bool shrink = true;                  // shrink every failure to a 1-minimal counterexample
};

// Result of the five properties on one document. outcome[i] for P(i+1): "held", "failed", "skipped" or "" (invalid).
struct DocumentResult {
    bool loaded = false;
    std::array<std::string, kRoundtripProperties> outcome;
    std::array<std::string, kRoundtripProperties> reason;  // failure detail or skip reason
};

// Checks one MGL text (or MGL JSON) document. `only` = 1..5 restricts the check to that property (the others stay "").
DocumentResult checkDocument(const std::string& text, const RoundtripOptions& options = {}, int only = 0);

struct PropertyCount {
    std::size_t checked = 0, held = 0, failed = 0, skipped = 0;
    std::map<std::string, std::size_t> skipReasons;
};

struct Counterexample {
    int property = 0;            // 1..5
    std::string set;             // songs | examples | generated | the caller's name
    std::uint64_t seed = 0;      // compile seed (and generator seed for the generated set)
    std::string inputSha256;     // sha256 of the original input text
    std::size_t statementsBefore = 0, statementsAfter = 0;
    std::string reason;          // the failure detail of the minimised document
    std::string text;            // canonical text of the minimised document (canonical JSON when no text can be produced)
    Json json() const;           // the stored counterexample object
};

// Statements of a document: one per element of every top-level array and one per other top-level member, mgl_version
// excluded.
std::size_t statementCount(const Json& canonical);
// Every document one removal away from `canonical` (each array element and each object member except mgl_version), in
// depth-first pre-order (larger removals first).
std::vector<Json> singleRemovals(const Json& canonical);

// Shrinks a document that fails `property` to a 1-minimal one; nullopt when the input does not fail it.
std::optional<Counterexample> shrinkCounterexample(const std::string& text, int property, const std::string& set,
                                                   const RoundtripOptions& options = {});

struct RoundtripSet {
    std::string name;
    std::size_t documents = 0, invalid = 0;
    std::array<PropertyCount, kRoundtripProperties> properties;
};

struct RoundtripReport {
    std::vector<RoundtripSet> sets;
    std::vector<Counterexample> counterexamples;  // one per failing (set, property, input); sorted by set, property, input sha256
    std::size_t failures() const;
    Json json() const;  // schema midigenesis.mgl.roundtrip.v1, deterministic
};

struct RoundtripInput {
    std::string set;
    std::string text;
};

// The generated input set: the first `options.fuzzSentences` valid MG-726 sentences for `options.fuzzSeed`.
std::vector<RoundtripInput> generatedInputs(const RoundtripOptions& options = {});
// The model examples of `mgl examples`.
std::vector<RoundtripInput> exampleInputs();

RoundtripReport runRoundtripSuite(const std::vector<RoundtripInput>& inputs, const RoundtripOptions& options = {});

}  // namespace mg::mgl
