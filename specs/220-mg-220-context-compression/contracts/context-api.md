# Contract: context compression API (MG-220)

The API is in the header `include/midigenesis/orchestration/context_compression.h`, namespace `mg::orch`. It is part
of mg_core and does not use Qt.

| Function | Contract |
|---|---|
| `compressContext(const Snapshot&, const ContextOptions&)` | Returns a `ContextSummary`. Deterministic; never exceeds the budget; keeps every lock and reference id or fails with `orch.ctx.budget_too_small` |
| `roleContextNeeds(std::string_view role)` | Returns the information classes kept for the role, sorted |
| `contextDetailName(ContextDetail)` | Returns `bars`, `runs` or `sections` |
| `retrieveNotes(const Snapshot&, const NoteQuery&)` | Returns a `NoteRetrieval` with exact notes; fails with `orch.ctx.bad_query` on an unknown track, a bad range or a bad limit |
| `retrievalToJson(const NoteRetrieval&)` | Serializes a retrieval result to JSON |

Constants:

| Constant | Value |
|---|---|
| `kMinContextBytes` | 1024 |
| `kMaxContextBytes` | 65536 |
| `kBytesPerTokenEstimate` | 4 |
| `kMaxConstraintValueInContext` | 120 |
| `kMaxRetrievedNotes` | 1024 |
