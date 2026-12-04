# Research: Locks by track identity (MG-829, R6-253)

## R1 Does the stored song format carry a track identity?
- Decision: yes; use `Track::id`.
- Rationale: include/midigenesis/core/score.h declares `StableId id` on Track; src/core/score.cpp writes and reads
  `"id"` for every track since schema v1; SMF import, MGL compile (keeps the base id of a locked track), generators
  and track operations allocate one.
- Alternatives: a new numbered schema migration adding an id column or a new composition schema version (rejected:
  the field exists; a version bump would change every stored hash and fixture).

## R2 How are id-less legacy tracks identified?
- Decision: stored order (k-th track of a name) at check time; real ids assigned in stored order on import.
- Rationale: stored versions are content-addressed and must not be rewritten; tests and older files may hold id 0.
- Alternatives: rewrite tracks on load (rejected: changes decoded scores against stored hashes and breaks equality
  checks of existing tests).

## R3 Violation key format
- Decision: `track:<name>` for unique names, `track:<name>#<position>` for shared names; refusal text appends
  `(track <n> of <total>)`.
- Rationale: violation keys are consumed by result ingestion, templates, MCP and recording; keeping the unique-name
  form keeps their text and tests.
- Alternatives: `track:<id>` everywhere (rejected: changes every consumer's messages).

## R4 Lock-change detection with duplicate names
- Decision: add per-track identity keys from the scores to the lock key sets in the workspace service and document
  bridge; keep LockSummary names.
- Rationale: name sets cannot see a lock change on one of two same-named tracks; LockSummary is part of envelope
  hashes.
