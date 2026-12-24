# Tasks: Parallel role merge reports harmonic-context conflicts (MG-1237)

**Input**: spec.md, plan.md, data-model.md, contracts/parallel-context.md
**Tests**: required by the ledger ACs (each AC names its test and planted failure).

## Phase 1: Setup

- [X] T001 Register test program `parallel_context_check` and CTest `core.parallel_role_context_stale` (PASS_REGULAR_EXPRESSION "context_stale_check: OK") in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `std::optional<bool> harmonicContext` to RoleJob, `conflictKind` ("overlap" | "context_stale" | "merged_draft") and `contextBars` (sorted 1-based) to JobReport, `bool contextCheck = true` to ParallelOptions, and `bool changesHarmonicContext(const RoleJob&)` (true for roles `harmony_specialist`, `form_specialist` unless overridden) in include/midigenesis/orchestration/parallel_roles.h

## Phase 3: User Story 1 - stale result held back (P1)

**Independent test**: `core.parallel_role_context_stale` case ac1 and the planted failure.

- [X] T003 [US1] In src/orchestration/parallel_roles.cpp single writer: set conflictKind "overlap" on the existing overlap conflict and "merged_draft" on the combined-draft conflict; after the overlap rule, compute shared bars with each earlier merged result (bars = cell bars union chordBars) and hold the result back as `context_stale` naming the first qualifying earlier key when either side changes harmonic context and the dependent side is not percussion-only (every touched track on channel index 9 in the base); store it as its own candidate; skip when `options.contextCheck` is false
- [X] T004 [US1] Extend BatchReport::digest in src/orchestration/parallel_roles.cpp to add `kind` and `context_bars` to a job object only for context_stale jobs (existing digests unchanged)
- [X] T005 [US1] Write tests/workspace/parallel_context/context_stale_check.cpp case ac1: song with Chords and Lead (and Drums on channel 10) tracks, harmony job adds Chords notes in bars 5-8, melody job adds Lead notes in bars 5-8; assert melody conflict kind context_stale, bars {5,6,7,8}, conflictWith harmony key, candidate stored, harmony merged; repeat over 1/2/8 workers x 10 runs with equal digests; reverse plan order holds back the harmony job; mock work functions only
- [X] T006 [US1] Planted failure in the same file: contextCheck=false merges both AC-1 jobs

## Phase 4: User Story 2 - unrelated work still merges (P1)

**Independent test**: `core.parallel_role_context_stale` case ac2 plus `core.parallel_roles_standalone`.

- [X] T007 [US2] Case ac2 in tests/workspace/parallel_context/context_stale_check.cpp: harmony bars 1-4 + melody bars 5-8 merge; harmony bars 5-8 + drums bars 5-8 merge; bass + melody same bars merge; explicit `harmonicContext=false` on a harmony role merges; analysis job never stale

## Phase 5: Polish

- [X] T008 Update the MG-373 header comment in include/midigenesis/orchestration/parallel_roles.h to name the MG-1237 rule and contract
- [X] T009 (2026-12-24, build-4.log, test-all-1.log: core.parallel_role_context_stale, core.parallel_roles_standalone passed) Build Release through the build token and run `core\.parallel_role` tests; record results in quickstart notes of the commit (run deferred to the final test run)

- [X] T010 Review fix: run the foundation stage of src/orchestration/full_song_workflow.cpp as a harmony batch and then a lead batch on the merged draft, with the check on
- [X] T011 Review fix: in tests/core_standalone/full_song_check.cpp check that every part of the composed draft is complete (lead included) and that each lead window reads the merged harmony of its bars (written, not run)
- [X] T012 (2026-12-24, group-logs/g4/test-fullsong-1.log: core.full_song_standalone and 41 other full-song tests passed, fullsong.fsc_qualify_local skipped as it needs a local model) Run `core.full_song_standalone` and the other full-song tests (run deferred to the final test run)

## Dependencies

T001, T002 -> T003 -> T004 -> T005, T006, T007 -> T008, T009. US1 and US2 share one test file (sequential).

## Implementation strategy

MVP = US1 (T001-T006); US2 adds the false-positive guards.
