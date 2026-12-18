#pragma once
// MG-3674 (owner decision 209): the no-LLM conformance companion. A seeded generator writes synthetic, non-musical
// charts that use every chart directive type in both dialects and all three chart versions, with boundary values and
// seeded edit plans; a runner feeds each chart through the product's own reader, expansion, check, extract/write and
// MIDI export and records what the product reported. Neither part states what any chart should do: research owns the
// expected outcomes and the adjudicator. Qt-free, no clock, no file or network access (the CLI does the file I/O).
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::chart::nollm {

inline constexpr const char* kFixturesSchema = "mg.nollm.fixtures/1";
inline constexpr const char* kRunSchema = "mg.nollm.run/1";
inline constexpr const char* kGeneratorId = "mg.nollm.gen";
inline constexpr int kGeneratorVersion = 1;
inline constexpr int kMaxCount = 5000;
inline constexpr const char* kNoReport = "no product report";
inline constexpr const char* kNoteIndexRule = "((k-1) mod n)+1";

// One catalogue row. `in_place` in the manifest means only that this catalogue lists the type for the chart's
// dialect and version; it is a fact about the generator, never a claim about the product.
struct DirectiveType {
    std::string id;      // <family>.<name>
    std::string family;  // header | pattern | section | take | other
    bool funk = true, industrial = true;
    int minVersion = 1, maxVersion = 3;
    std::string form;    // the line form the generator writes, with its value ranges
};
const std::vector<DirectiveType>& catalogue();
bool listed(const DirectiveType& t, bool funk, int version);
std::string generatorDescription();  // id, version, catalogue and value rules, LF text
std::string generatorSha256();       // sha256 of generatorDescription()

struct FixtureChart {
    std::string fixture;  // F0001
    std::string file;     // F0001.chart
    std::string text;     // LF only
};
struct FixtureSet {
    Json manifest;
    std::vector<FixtureChart> charts;
};
// count 1..kMaxCount (nollm.count otherwise). Deterministic in (seed, count, generator version).
Result<FixtureSet> generateFixtures(std::uint64_t seed, int count);
// Amendment 001 (research ruling 2026-12-17): the single-directive TAKE-bounds class. One TAKE line per chart on a
// fixed clean base, through a fixed list of kTakeBoundsCases cases (ticks outside the section and the reader's
// 0..1e8 bounds); count selects the first N (1..kTakeBoundsCases). The seed is recorded and changes nothing.
inline constexpr int kTakeBoundsCases = 29;
std::string takeBoundsDescription();
Result<FixtureSet> generateTakeBounds(std::uint64_t seed, int count);

struct RunOutput {
    Json run;
    std::vector<std::pair<std::string, std::string>> files;  // relative path -> bytes (midi/*.mid, edits/*.chart)
};
// Refuses nollm.outcomes_hash (not 64 lower-case hex), nollm.manifest (not mg.nollm.fixtures/1 or malformed) and
// nollm.fixture_digest (a chart missing from `charts`, keyed by file name, or not matching its sha256) before running.
Result<RunOutput> runFixtures(const Json& manifest, const std::map<std::string, std::string>& charts,
                              const std::string& outcomesSha256, const std::string& manifestSha256,
                              const std::string& engine);

// Keys that must never occur, at any depth, in the manifest or the run record.
const std::vector<std::string>& forbiddenKeys();
std::optional<std::string> findForbiddenKey(const Json& value);

}  // namespace mg::chart::nollm
