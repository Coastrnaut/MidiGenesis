---
description: "Task list for MG-1458 Name what bound two near-identical variants (AC-1)"
---

# Tasks: MG-1458 Name what bound two near-identical variants (CAP-0137, AC-1)

**Tests**: required by the ledger acceptance (AC-1 here; AC-2..AC-4 are splits B..D in spec.md).

**Feature CTest regex**: `^core\.variant\.binding_constraint_named$|^core\.variant_(jobs|distinct)$`

**Planted faults** (inside the test driver only):
- F1 (ledger fault, no constraint named): the driver scores a copy of the results with every `bound` list emptied; the scorer must count 0 of 10 and report failure (proves the 9-of-10 check is live).
- F2: the driver adds a lock to one unconstrained pair's base copy; the pair must now name "lock" (proves the unconstrained pairs are not silently skipped).
- F3: a clearly different pair whose scope is fully locked must give no entry (the near-identical rule comes before any constraint).

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/variant_binding_check.cpp printing `variant_binding_check: OK`, modelled on the driver of `core.variant_distinct` (tests/composer_controls.cmake)
- [ ] T002 Register `core.variant.binding_constraint_named` in tests/composer_controls.cmake (mg_test_program mg_core_tests, link mg_core, PASS_REGULAR_EXPRESSION "variant_binding_check: OK", TIMEOUT 300)

## Phase 2: Foundational

- [ ] T003 Add include/midigenesis/orchestration/variant_binding.h: `BindingScope {tracks, fromBar, toBar}` ("1-based inclusive"), `BindingInput`, `BindingConstraint {kind lock|plan_field|range, detail, fromBar, toBar}`, `NearPair {a, b, share, bound; text()}`, constants `kNearShare = 0.10`, `kLockShare = 0.50`, `kNarrowSpan = 7`, `variantBinding(const BindingInput&)`, `nearPairsJson(...)`

## Phase 3: User Story 1 - binding constraint named (P1)

**Goal**: near-identical pairs carry their binding constraints. **Independent test**: the test above.

- [ ] T004 [US1] In src/orchestration/variants/variant_binding.cpp implement the near-identical share (same track, pitch, start and duration, never by id; a changed note counts once; notes of the scope tracks starting in the scope bars; share <= kNearShare or both empty)
- [ ] T005 [US1] Implement lock (Note::locked, Track::locked, `regionLocksOf`/`regionLockCovers` notes kind, `lockedSectionRegions`; share >= kLockShare), plan field (TrackStmt/SectionOverride `theme`, `anchors`, `variation == 0` overlapping the scope) and range (`ConstraintKind::Range` value `<Track> <low>-<high>`, or plan `registerLow`/`registerHigh`; span <= kNarrowSpan; unreadable values ignored); order lock, plan field, range
- [ ] T006 [US1] Add `VariantJobService::binding(const ws::EventId& job)` in include/midigenesis/orchestration/variant_jobs.h and src/orchestration/variants/variant_jobs.cpp: `load(job)`, stored rows' `loadCandidate`, the base envelope (score, plan, constraints) read from the stored candidates' `record.baseRevision` (pairs whose bases differ are skipped with a note, never compared) and the scope from the job spec's `tracks` and the task region bars; call `variantBinding`; store nothing
- [ ] T007 [US1] Driver: the 14-case table (4 lock, 3 range, 3 plan field, 2 unconstrained near-identical, 2 clearly different), each from one small offline song with planted variant copies; assert >= 9 of 10 name the planted kind first, unconstrained give the information text with empty `bound`, different pairs give no entry; one case through `VariantJobService::binding` on a real job of the native engine (`nativeVariantGenerator`) to cover the stored path; F1-F3

- [ ] T010 [US1] Driver `edgeCheck` (SC-004): other ids, one and two of three tracks held, a second section of the same name, a track name with a space, a share below 1%; a plan field or range counts only when it holds half of the scope's notes

## Phase 4: Polish

- [ ] T008 Run the feature regex through the test token; `core.variant_jobs` and `core.variant_distinct` pass unchanged
- [ ] T009 Splits B (AC-2), C (AC-3, after MG-1455) and D (AC-4) for the studio window slot are proposed in spec.md for the lead to allocate

## Dependencies

T001-T003, then T004-T007.

## Implementation Strategy

Single story; offline; no provider.
