// The evidence registry of the evidence pipeline (MG-908, port of scripts/experiments/evidence.py index, generate,
// load_registry, check, order, current_key and reuse_check). Results reproduce the Python documents byte for byte in
// the pretty form; messages equal the Python ones except the parts Python takes from its JSON parser or a dict repr
// (a malformed registry entry and a JSON syntax error keep the Python prefix).
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

inline constexpr const char* kRegistrySchema = "midigenesis.r6.evidence_registry.v1";
inline constexpr const char* kCheckSchema = "midigenesis.r6.evidence_check.v1";

struct IndexRow {
    std::string title, weight, cost, sha256;
    std::vector<std::string> features;
    std::optional<std::string> text;  // the entry text, absent when no `## Exx` section exists
};

std::map<std::string, IndexRow> experimentsIndex(const fs::path& root);   // evidence.index (exit 3 when unreadable)
std::vector<std::string> studioSteps(const fs::path& root, const std::string& r6);
mg::Json generateRegistry(const fs::path& root);                         // evidence.generate
mg::Json loadRegistry(const fs::path& path);                             // evidence.load_registry (3 / 5)
mg::Json checkRegistry(const fs::path& root, const mg::Json& reg);       // evidence.check
std::vector<std::string> registryOrder(const mg::Json& reg);             // evidence.order (5 on a cycle)
std::pair<std::optional<mg::Json>, std::string> currentKey(const fs::path& root, const std::string& entrySha);
std::pair<bool, mg::Json> reuseCheck(const fs::path& root, const std::string& id, const std::optional<mg::Json>& key);

}  // namespace mgevidence
