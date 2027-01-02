// MG-2151 (CAP-0519): where each outside reference and its licence label came from. The ledger may hold a top-level list
// "references": {"id", "kind", "title", "labels": [{"licence", "origin": {"obtained_from", "obtained_how", "obtained_on",
// "recorded_by", "licence_source"}}]}. The last label is the current one; a new label is added, never written over an old
// one. A label without a full origin is not saved, and `validate` names one that is stored. An origin that is exactly
// {"state": "unrecorded"} passes the check (only the import of MG-1730 writes it). A ledger without the list is
// treated as before. Rules: specs/2151-mg-2151-ledger-tool-mg-ledger-system-persist/spec.md, sessions of 12-22 and 12-31.
#pragma once

#include "json.h"
#include "ledger.h"

#include <string>
#include <vector>

namespace mgledger {

inline constexpr const char* kReferencesKey = "references";

// One message per problem of the stored list, naming the entry, the label and the field but never a refused value.
// Empty when the ledger has no list.
std::vector<std::string> referenceViolations(const Value& doc);

// `mg_ledger reference add|relabel|list ...` (contracts/reference-command.md). A refusal prints its code and reason on
// stderr, exits 2 and writes nothing.
int cmdReference(const Paths& paths, const std::vector<std::string>& rest);

}  // namespace mgledger
