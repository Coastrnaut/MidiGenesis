# Contract: edit transaction scope (MG-2471)

Header `include/midigenesis/orchestration/edit_transaction_scope.h` (mg_core, namespace mg::orch):

- `inline constexpr const char* kEditTransactionScopeSchema = "mg.edit.transaction_scope/1";`
- `Json editTransactionScope();` returns the document of data-model.md; identical bytes every call.
- `std::vector<std::string> checkScopeStatement(const Json& doc);` returns the missing or wrong claims, each named
  `<surface>.<field>` or `batch.<field>` or `schema`/`surfaces`; empty = complete.

Guarantees stated (and proved by `backlog.r8_198.ac01`):
1. One change request or one change sequence is one store write transaction: all stored or none.
2. One writer at a time on a workspace store; the head token is re-read inside the transaction; a different token is
   refused `ws.service.stale`; nothing is stored; the product never retries or rebases it.
3. People (`gui`, `cli`) may write any branch subject to locks; agents (`mcp`, `agent_batch`) only draft branches.
4. A parallel batch reads one immutable base snapshot; one writer records in plan order; when the base head moved, no
   merged draft is written (`base_moved`) and every accepted result stays a candidate.
