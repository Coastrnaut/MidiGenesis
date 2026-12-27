#pragma once
// Transaction scope of concurrent edits (MG-2471, extends MG-373). Contract:
// specs/2471-mg-2471-extends-mg-373-parallel-role-execution/contracts/transaction-scope.md.
// States, as one constant document (mg.edit.transaction_scope/1), how edits from the studio window (gui), the command
// line (cli), the musical tools (mcp) and a parallel role batch (agent_batch) are serialized: one change request or one
// change sequence is one store write transaction; one writer at a time re-reads the branch head inside it and refuses a
// different base token as ws.service.stale with nothing stored, never retried or rebased; agents write draft branches
// only; a parallel batch over a moved base writes no merged draft and keeps every candidate. Nothing here changes those
// rules (MG-322, MG-324, MG-373 own them); backlog.r8_198.ac01 proves each claim. Part of mg_core: no Qt, no network.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::orch {

inline constexpr const char* kEditTransactionScopeSchema = "mg.edit.transaction_scope/1";

// The statement; the same bytes every call (Json::dump is canonical).
Json editTransactionScope();

// The missing or wrong claims of `doc` against the statement, each named "schema", "surfaces", "<surface>.<field>" or
// "batch.<field>", in document order; empty = complete.
std::vector<std::string> checkScopeStatement(const Json& doc);

}  // namespace mg::orch
