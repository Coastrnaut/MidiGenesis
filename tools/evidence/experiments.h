// Helpers of scripts/experiments shared by the MG-908 ports: freeze.py (read_text_lf, entry_texts, sha256_text, the
// experiments path and runner version), run_experiment.py (scripts_sha256, sha256_lf, exe, the version fields) and
// evidence.py read_json and its Python-repr of short values.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kExperimentsFile = "docs/lab/round6/experiments-r6.md";
inline constexpr const char* kRegistryFile = "scripts/experiments/evidence_registry.json";
inline constexpr const char* kIdMapFile = "docs/lab/engineering/rounds/round6/id-map.json";
inline constexpr const char* kPromptsFile = "docs/lab/round6/prompts.md";
inline constexpr const char* kEvidenceBuildFile = "docs/lab/engineering/rounds/round6/evidence-build.json";
inline constexpr const char* kFixtureManifestFile = "tests/fixtures/r6/manifest.json";
inline constexpr const char* kResultsDir = "docs/lab/engineering/rounds/round6/results";
inline constexpr const char* kRunnerVersion = "r6-runner/1.0.0";

std::optional<std::string> readTextLf(const fs::path& p);       // freeze.read_text_lf (bytes, CRLF -> LF)
std::map<std::string, std::string> entryTexts(const std::string& text);  // freeze.entry_texts
std::vector<std::string> splitLf(const std::string& text);      // str.split("\n")
std::optional<mg::Json> readJson(const fs::path& p);            // evidence/run_experiment read_json: None on any failure
std::optional<std::string> scriptsSha256(const fs::path& root); // run_experiment.scripts_sha256
int entryNumber(const std::string& id);                         // int(id[1:])
std::string pyRepr(const mg::Json& v);                          // repr() of None, bool, int, str (short values)
bool entryIdOk(const std::string& id);                          // freeze.ENTRY_ID ^E\d+$
fs::path exePath(const fs::path& folder, const std::string& name);  // run_experiment.exe

}  // namespace mgevidence
