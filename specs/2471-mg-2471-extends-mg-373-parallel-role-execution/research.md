# Research: MG-2471

## R1 Where the serialization already lives
- Decision: state, do not change. MG-322 `WorkspaceService::commit` re-reads the branch head inside the single store write
  transaction and refuses a different token as `ws.service.stale`; `commitSequence` writes several requests in one
  transaction; MG-324 `WriterQueue` runs jobs one at a time and never retries or rebases; `MemoryWorkspaceStore` (and the
  SQLite adapter's BEGIN IMMEDIATE) allow one writer at a time; agents may not commit to main; MG-373 `runParallelBatch`
  records results in plan order on one thread and sets `baseMoved` with no merged draft when the base head moved.
- Rationale: AC-1 asks to state the scope; the behaviour exists and passed.
- Alternatives: a new cross-surface lock manager (rejected: duplicates the single writer).

## R2 Form of the statement
- Decision: a constant `mg::Json` document built in code, schema `mg.edit.transaction_scope/1`, keys sorted by mg::Json
  dump, plus a pure validator `checkScopeStatement(doc)` that lists missing surfaces/claims.
- Rationale: machine-readable, deterministic, testable with planted removals.
- Alternatives: a markdown table only (cannot be checked by a test).

## R3 How to drive four surfaces in one process
- Decision: one MemoryWorkspaceStore; each surface opens its own WorkspaceService (`WorkspaceService::open`) on its own
  thread, the way separate processes open one workspace file; a std::latch-like start barrier releases them together.
- Rationale: real code paths, real contention on the store's writer lock.

## R4 Planted faults
- Decision: the check's judge `judgeConcurrentOutcome(observed)` is applied to the real outcome (must pass) and to four
  planted outcomes (two stored from one base; an agent commit on main stored; a merged draft over a moved base; a
  statement with one claim or surface removed) which must each fail with a named reason.

## Line references (T001)
- src/workspace/service.cpp:577-578 agent on main refused `ws.service.not_permitted`; :582-584 stale check (before the
  no-change check at :807-808), inside the single write transaction (:805 "Compare-and-commit").
- src/orchestration/parallel_roles.cpp:564-568 moved head sets `baseMoved` and writes no merged draft.
- include/midigenesis/workspace/writer_queue.h:7-11 one job at a time, stale returned, never retried or rebased.
