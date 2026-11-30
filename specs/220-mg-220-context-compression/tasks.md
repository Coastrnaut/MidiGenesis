# Tasks: MG-220 Context compression

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/context-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/context_compression.h per contracts/context-api.md: `ContextOptions` (maxBytes "6000 (1024..65536)", maxTokens ">= 256", focus window "1-based, at most 64 bars"), `ContextDetail`, `ContextSummary`, `NoteQuery` (maxNotes "1..1024, default 256"), `RetrievedNote`, `NoteRetrieval`, `compressContext`, `roleContextNeeds`, `contextDetailName`, `retrieveNotes`, `retrievalToJson` (FR-001..FR-006)

## Phase 2: User Story 1 - Bounded summary (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_context.cpp: `boundedLong` (a ~1200 s lead-composer plan compiled; budgets 1024..65536: success -> bytes <= budget, detail never finer at a smaller budget; token budget -> bytes <= 4 x tokens), `deterministic`, `levels` (generous budget -> bars with one entry per bar; tight budget -> runs or sections), `badOptions` (maxBytes 1023 / 65537, maxTokens 100, unknown role, focus window of 65 bars) (FR-001, FR-002, SC-001)

## Phase 3: User Story 2 - Identifiers (P1)

- [X] T003 [US2] Write failing tests `locksAndReferences` (40 locked notes, a locked track, a locked chord, a locked section; for every role in builtinRoleProfiles() and budgets 2048..65536: every successful summary lists the snapshot's locks exactly and contains the revision, every section label, track name, motif name and identity and constraint id; independent recount) and `budgetTooSmall` (1024 bytes on the long fixture with many locks -> orch.ctx.budget_too_small, no partial text) in tests/unit/test_orch_context.cpp (FR-003, SC-002)

## Phase 4: User Story 3 - Role needs and retrieval (P2)

- [X] T004 [US3] Write failing tests `roleNeedsAtSections` (harmonic_analyst at section detail: chord symbols per section equal an oracle from score chords; rhythmic_analyst: per-section per-track note counts equal an oracle; melody_specialist: motif notes present; non-needed classes listed in `omitted` only), `retrieval` (track + bars equal an independent filter in documented order; ids incl. a missing one; truncation at maxNotes; unknown track and bad range -> orch.ctx.bad_query), `minimization` (no promptMinimizationViolation; a secret-like constraint value is "[redacted]"; the composition title absent) in tests/unit/test_orch_context.cpp (FR-004..FR-006, SC-003, SC-004)
- [X] T005 Add a context step to tests/core_standalone/orchestration_check.cpp (a bounded summary keeps the locks)
- [X] T006 Record the failing build to .autonomy/evidence/MG-220/red-phase-build.log
- [X] T007 Implement src/orchestration/context_compression.cpp per spec Clarifications

## Phase 5: Polish

- [X] T008 [P] Write docs/orchestration/context-compression.md and the MG-220 note in docs/research/round2-musical-intelligence.md
- [X] T009 Run the native checks and save .autonomy/evidence/MG-220/feature-check.log
- [X] T010 Commit `feat(mg-220): ...` without attribution trailers

## Dependencies

T001 -> T002..T005 -> T006 -> T007 -> T008..T010.

## Parallel opportunities

T008 alongside T009 preparation.

## Implementation strategy

MVP = US1 + US2 (bounded, identifier-preserving summaries); then role needs and retrieval.

## Phase 6: Convergence

- [X] T011 Raise the default ContextOptions::maxBytes to 8192 in include/midigenesis/orchestration/context_compression.h (and data-model.md, docs) and add test `defaultsFitLongComposition` in tests/unit/test_orch_context.cpp (default options succeed on the ~1200 s fixture) per US1/FR-001 (partial)
