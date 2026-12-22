---
description: "Task list for MG-1451 Candidate chooser, musician: create"
---

# Tasks: MG-1451 Candidate chooser, musician: create (CAP-0133)

**Tests**: required by the ledger acceptance.

**Feature CTest regex**: `^core\.candidate\.(scoped_regeneration|restyle_keeps_melody|reimport_against_origin)$`

**Planted faults** (inside the test driver only):
- F1 (scoped_regeneration): a wrapper alters one note one bar outside the scope in an alternative's composition before the store step; the request must be refused by the scope check and nothing stored. A route that stores without the check fails the test.
- F2 (scoped_regeneration): the driver compares main's bytes after a reject; a reject route that commits to main fails it.
- F3 (restyle_keeps_melody): the driver changes one melody note in a copy of a restyle result and passes it to the pure check `checkRestyleKeepsMelody(before, after, melodyTrack)`, expecting `cand.restyle.melody_changed`; it also checks the real restyle candidate passes that check. A restyle route without the check, or a check that misses the change, fails the test.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/scoped_candidates_check.cpp (modes `scoped`, `restyle`; prints `scoped_candidates_check <mode>: OK`), modelled on tests/core_standalone/reimport_candidate_check.cpp
- [ ] T002 Register `core.candidate.scoped_regeneration` and `core.candidate.restyle_keeps_melody` in tests/candidate_comparison.cmake (link mg_core, PASS_REGULAR_EXPRESSION, TIMEOUT 300)

## Phase 2: Foundational

- [ ] T003 Add include/midigenesis/orchestration/scoped_candidates.h with `ChooserScope {kind track|region|phrase, tracks, startBar, endBar (half-open, 0-based), engine}`, `AlternativesRequest {scope, count 1..8, seed, actor}`, `Alternative {candidateRecord, branch, seed, metricChanges, duplicateOf}`, `RestyleRequest {style, seed}`, `Status checkRestyleKeepsMelody(const Composition& before, const Composition& after, StableId melodyTrack)` (melody notes and `sections` byte-identical, else `cand.restyle.melody_changed`), `RestyleResult {candidateRecord, branch, melodyTrack, regenerated, skipped}`
- [ ] T004 Add src/orchestration/candidates/scoped_candidates.cpp with a helper that stores one composition as a candidate of a chooser task: commit on a draft branch named by `freeDraftBranchName` (include/midigenesis/orchestration/reimport_candidate.h) from the main head, create the chooser session and task once per request (`SessionService::create`, `addTask` in include/midigenesis/orchestration/session_service.h), build the `StagedCandidateCheck` (include/midigenesis/orchestration/result_ingestion.h) and call `storeStagedCandidate` (include/midigenesis/orchestration/candidate_store.h); re-run `cmake --preset windows-msvc-ninja` (src/CMakeLists.txt globs sources)

## Phase 3: User Story 1 - scoped alternatives (P1)

**Goal**: N alternatives of one scope; outside identical. **Independent test**: `core.candidate.scoped_regeneration`.

- [ ] T005 [US1] Validation in src/orchestration/candidates/scoped_candidates.cpp: count outside 1..8 → `cand.choose.count`; unknown track or bars outside the song → `cand.choose.scope`; phrase not one track or crossing a section of `Composition::sections` → `cand.choose.phrase`; track scope engine missing, equal to the recorded engine or unavailable for the role → `cand.choose.engine` (message lists available engines)
- [ ] T006 [US1] `scopedAlternatives`: for k in 0..count-1 copy the main composition, `edit::regenerateRegion(copy, spec)` with `seed = request.seed + k` and `strategy = engine` (track scope), then `edit::checkScopedResult(before, copy, scope)`; any failure refuses the whole request before anything is stored; store each passing composition with the T004 helper
- [ ] T007 [US1] Metric changes per alternative from `compareCandidates(service, record, "")` (include/midigenesis/orchestration/approval_inbox.h), unknown stays unknown; `duplicateOf` when the canonical note hash equals an earlier alternative's
- [ ] T008 [US1] JSON view per contracts/scoped-candidates.md in src/orchestration/candidates/scoped_candidates.cpp
- [ ] T009 [US1] Driver `scoped` in tests/core_standalone/scoped_candidates_check.cpp: track, region and phrase scopes with N = 3; outside-scope identity per candidate; main bytes unchanged; reject each through the existing inbox reject and main unchanged; N = 0 and N = 9 refused with nothing stored; locked scope refused; phrase across sections refused; an engine whose output does not depend on the seed on that scope (picked from the registry in the driver; skip with a logged note if none) gives `duplicateOf` on the second alternative; faults F1, F2

## Phase 4: User Story 2 - restyle keeping melody (P2, proposed part B)

**Goal**: one restyle candidate. **Independent test**: `core.candidate.restyle_keeps_melody`.

- [ ] T010 [US2] `restyleCandidate` in src/orchestration/candidates/scoped_candidates.cpp: melody = first `TrackRole::Lead` track, none → `cand.restyle.no_melody`; regenerate every other unlocked track over the whole song with the style's engine for its role; locked tracks listed in `skipped` with reason `locked`; after regeneration call `checkRestyleKeepsMelody`; store with the T004 helper
- [ ] T011 [US2] Driver `restyle`: melody notes and sections identical; at least one accompaniment track differs; locked accompaniment skipped; no-Lead song refused; fault F3

## Phase 5: Polish

- [ ] T012 Honesty-reasons entry (tests/r6/end_user_paths/honesty-reasons.json) and core-step-dropped rows (tests/governance/gate_core_step/core-step-dropped-tests.tsv) if needed; regenerate the interface index if the new `cand.choose.*` codes are indexed
- [ ] T013 Run the feature regex and `^governance\.(interface_index|r6_test_honesty)$` through the test token

## Dependencies

T001-T004 first; US1 then US2 (shared helper and driver). If the lead splits restyle into part B, T010-T011 move with it.

## Implementation Strategy

MVP: US1. Offline engines only, no provider.
