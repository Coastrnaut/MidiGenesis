// The experiment entries as scripts/experiments/freeze.py load() reads them (MG-912, Round 7 G2; shared with MG-910 and
// MG-911): entries in experiments-file order (a repeated heading keeps its first position and its last text, as a
// Python dict does), the `- **Name**: value` fields and the values the evidence commands use.
#pragma once

#include "files.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

inline constexpr const char* kRulesFile = "docs/lab/engineering/rounds/round6/claim-table-rules.md";
inline constexpr const char* kFrozenFile = "scripts/experiments/frozen.json";

struct Entry {
    std::string id;       // Exx
    std::string number;   // id[1:]
    std::string text;
    std::map<std::string, std::string> fields;
    std::string sha256;
    std::optional<std::string> indexSha256;
    std::string weight;
    std::optional<std::string> family;  // None when empty, starting with "none" or "-"; else the first word
    std::vector<std::string> moves;
    std::vector<std::string> methods;
    std::optional<std::string> supportRule;
    std::optional<std::string> field(const std::string& name) const;
};

struct Entries {
    std::vector<Entry> list;  // experiments-file order
    std::map<std::string, std::string> index;  // Index hashes by id
    const Entry* find(const std::string& id) const;
};

std::vector<std::string> pyList(const std::optional<std::string>& value);  // freeze._list
Entries loadEntries(const fs::path& root);  // freeze.load; throws EvidenceError exit 3 when the file is unreadable
std::string titleOf(const Entry& e);        // evidence.title_of
std::optional<std::string> rulesSha256(const fs::path& root);  // freeze.rules_sha256

}  // namespace mgevidence
