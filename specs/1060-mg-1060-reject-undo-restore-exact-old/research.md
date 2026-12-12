# Research: MG-1060

## R1 Where proposals live
- Decision: in-memory `ProposalSet` in the edit unit (core value class).
- Rationale: clarified; MG-1072 owns stored reject-all and distinctness in the candidate store (S14).
- Alternatives: candidate store records now (collides with MG-1072's files).

## R2 Undo path
- Decision: `ws::DocumentBridge::undo()/redo()`, the path the studio uses.
- Rationale: tests the real undo stack (MG-379) and its recorded target instead of a test-only restore.
- Alternatives: `WorkspaceService::restore` with a hand-picked target (bypasses the undo stack).

## R3 Crash simulation
- Decision: drop the service, keep `MemoryWorkspaceStore`, reopen.
- Rationale: the service holds no unstored state; a crash before commit equals "nothing committed". The memory store is
  Qt-free, so the check stays in the core-only test set.
- Alternatives: SQLite store in a temp folder (Qt; covered by existing workspace_qt fault tests).

## R4 Study eligibility home
- Decision: a tiny core function over metadata (`source`, `source.rights`).
- Rationale: consumers (MG-1045 kit, exporters) are in different modules; core is the common base and adds no edge.
- Alternatives: in generators (export/analysis would gain an edge to generators... export already has one, but the kit
  does not).
