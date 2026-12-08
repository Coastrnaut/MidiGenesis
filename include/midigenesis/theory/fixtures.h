#pragma once
// MG-924..MG-926 (Round 7, group G5a): the MG-725 theory fixture generator, ported from scripts/experiments/validity.py
// (`theory generate`, `write-v2`, `check`, `write-manifest`, `check-definitions`). Constructed, labelled music-theory
// passages whose labels come from construction and from the frozen definitions only.
//
// Independence (research review I1, CTest governance.r7_generator_independence): this module and its sources include
// and link only core headers (json, random, sha256) and this header; never the product theory checker, the key
// estimator, or the cadence and voice-leading code. The detector used to accept a draw is the frozen definitions'
// exhaustive procedure as written in validity.py, not a product checker.
//
// Qt-free, offline, deterministic: every draw comes from mg::RandomStream with the validity.py seeds; the bytes do not
// depend on the thread count.
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::theory::fixtures {

// Relative path (under the split folder or the fixture root) -> file bytes, in byte order (Python `sorted`).
using FileMap = std::map<std::string, std::string>;

struct Generated {
    FileMap files;
    // Plan group -> relative paths in plan order (each item's own paths sorted), as validity.py `generate`.
    std::map<std::string, std::vector<std::string>> groups;
};

// The canonical JSON bytes validity.py writes: compact `dumps` (sorted keys, `,`/`:` separators, final LF) and the
// manifest form (`indent=1`, final LF).
std::string dumpsCompact(const Json& value);
std::string dumpsIndent1(const Json& value);

// sha256 of the sorted lines "<path> <sha256>\n" (validity.py set_hash).
std::string setHash(const std::map<std::string, std::string>& pathToSha256);

// MG-924: the version 1 split ("dev" or "test"), with the definitions sha256 every label carries. threads in [1, 4];
// the output is the same for every thread count. Errors: theory.fixtures.split (unknown split),
// theory.fixtures.internal (a search past its restart limit or a worked example that disagrees with its text).
Result<Generated> generateV1(const std::string& split, const std::string& definitionsSha256, int threads = 4);

// MG-925: the fixed repository-relative input paths of version 2 (validity.py FIXTURES, V2_DEFINITIONS, V2_AMENDMENTS).
inline constexpr const char* kV1FixturesDir = "tests/r6/theory/fixtures";
inline constexpr const char* kV2DefinitionsPath = "docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md";
inline constexpr const char* kV2Amendment1Path =
    "docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-1.md";
inline constexpr const char* kV2Amendment2Path =
    "docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-2.md";

struct V2Inputs {
    FileMap v1Dev;  // file name -> bytes of every file in tests/r6/theory/fixtures/dev
    std::string definitionsV2Sha256;
    std::string amendment1Sha256;
    std::string amendment2Sha256;
};

// MG-925: the version 2 set (validity.py build_v2): "dev/<file>" for the relabelled and new passages plus
// "manifest.json", from committed bytes only. Error: theory.fixtures.input (an input that does not parse or a
// relabelled label whose note list is missing).
Result<FileMap> generateV2(const V2Inputs& inputs);

// MG-926: validity.py `theory check`, `write-manifest` and `check-definitions`, with validity.py's problem strings in its
// order. File maps hold the split's files by name (no "dev/" prefix). An empty list means pass.
std::vector<std::string> labelProblems(const FileMap& files, int threads = 4);
std::vector<std::string> countProblems(const FileMap& files, const std::string& split);
// The manifest check of the committed dev files; regenerate adds both splits' regeneration (validity.py check()).
std::vector<std::string> checkV1(const FileMap& committedDev, const Json& manifest, const std::string& definitionsSha256,
                                 bool regenerate, int threads = 4);
// The seven planted defects of validity.py self_test_check (in-memory copies); returns the cases not reported.
std::vector<std::string> selfTestCheck(const FileMap& committedDev, const Json& manifest, const std::string& definitionsSha256);
// "dev/<file>" and "manifest.json" of a new version 1 manifest; definitions, generator and test.regenerate are carried
// from `oldManifest`. Errors: theory.fixtures.refused (definitions changed, or label or count problems).
Result<FileMap> writeManifestV1(const Json& oldManifest, const std::string& definitionsSha256, int threads = 4);
std::vector<std::string> definitionsProblems(const std::string& text, const std::string& manifestSha256,
                                             const std::string& actualSha256);
// The three planted cases of validity.py check_definitions --self-test; returns the cases not reported.
std::vector<std::string> selfTestDefinitions(const std::string& definitionsBytes, const std::string& manifestSha256);

// MG-940 (Round 7 M4, E51 analysis): the exhaustive detector of validity.py `detect` on a notes document
// (mg.theory.notes/1), as finding JSON (mg.theory.finding/1) in detection order. Independent of the product checker.
std::vector<Json> detectV1(const Json& notesDoc);

}  // namespace mg::theory::fixtures
