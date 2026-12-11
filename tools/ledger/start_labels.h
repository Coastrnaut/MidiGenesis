// MG-1143 (CR-08): the start-label file docs/lab/engineering/backlog/start-labels.tsv, read by
// `mg_ledger backlog --recordable` (backlog.h). One row per open id: `id<TAB>label<TAB>reason`, label one of PRE, WIN,
// X06, T6, AFTER-PAID-WINDOW. Standard C++20 only; no Qt, no mg_core.
#pragma once

#include "json.h"

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace mgledger {

inline const char* const kStartLabelsRel = "docs/lab/engineering/backlog/start-labels.tsv";

// The label vocabulary in its fixed order (the order of the output header).
const std::vector<std::string>& startLabelVocabulary();

struct StartLabel {
    std::string label, reason;
};

// Reads and checks the file against the ledger features. On success returns true and fills `labels` (id -> label);
// rows for passed ids are kept out without error. On failure returns false and sets `error` to
// "start-labels.tsv:LINE: <error> <value>" (a missing file is line 0, "missing file").
bool readStartLabels(const std::filesystem::path& file, const Value& features, std::map<std::string, StartLabel>& labels,
                     std::string& error);

}  // namespace mgledger
