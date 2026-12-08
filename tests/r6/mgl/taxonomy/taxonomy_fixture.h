// MG-974 (Round 7 HC): test-only C++ port of tests/r6/mgl/taxonomy/fixture.py (MG-739 planted fixture root for the
// MGL diagnostic taxonomy tests). A small recorded corpus shaped like the loader's source kinds: an MG-286 run (a
// failed cell with a compiler-form error after one repair, an accepted cell with its plan, a failed cell whose error has
// no code, one call), an MG-642 song (a first-turn refusal with a registered and an unregistered lint code, its accepted
// retry, a revision refused by a lint code, an MGL-text stage, one call), an MG-201-shaped session, a registry subset
// and P1-shaped refusal rows. The file bytes are the ones fixture.py writes (Python json.dumps layout, insertion order
// where fixture.py does not sort), so the source hashes in the taxonomy equal the committed taxonomy.json.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace tax {

extern const char* const kCanary;    // corpus.py CANARIES[0], copied by hand
extern const char* const kFreeText;  // fixture.py FREE_TEXT

// Builds the fixture under root; canary is "", "stage", "cell" or "p1" (plants the canary string there).
std::filesystem::path makeRoot(const std::filesystem::path& root, const std::string& canary = std::string());

// The studio arguments of fixture.py args(): corpus taxonomy --root R --sources R/sources.json --registry
// R/registry.json --p1 R/RESULTS.md, followed by extra.
std::vector<std::string> args(const std::filesystem::path& root, const std::vector<std::string>& extra);

}  // namespace tax
