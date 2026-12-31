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

## Phase 5: The window, and the other acceptance lines (open; the feature stays pending until they are built)

- [ ] T011 (AC-1, the report a person reads) The variant list says why two variants are nearly the same. What the person does: selects a finished variant job in the studio. What they see under the list, only for variants that are nearly identical: which two, how many percent of the notes differ, and the lock, plan field or range that held them together, or that none explains it. The text comes from VariantJobService::binding.
  - proof 1: a job with a locked passage shows the sentence of the MG-1458 report with the numbers of the list. Test gui.variant.binding_shown [planted: the variants are numbered from 0]
  - proof 2: variants that differ show no line
  - proof 3: for a pair without a constraint the line is plain information and not a warning
  - proof 4: when the versions can't be read the list stays usable and says that the comparison wasn't possible
- [ ] T012 (AC-2) Every candidate says whether it is in memory, a saved draft or approved. What the person sees: beside each edit in the candidate list one of three words: in memory, saved draft, or approved on a branch with the branch's name.
  - proof 1: one edit of each kind shows its own label, and the label changes when the edit is saved and when it is approved. Test gui.candidate.persistence_level_label [planted: all three show the same label]
  - proof 2: after a restart nothing is labelled in memory
- [ ] T013 (AC-3, after MG-1455) A result that changes nothing is named so, with its reason. What the person sees: a result without any change isn't offered as a candidate; it is listed with the reason why it was held back, before a new take is offered. It uses the reasons of MG-1455, so MG-1455 comes first.
  - proof 1: a result that changes nothing is labelled as such with its stored reason and can't be approved. Test gui.approval_inbox.noop_reason [planted: it is shown as a normal candidate]
  - proof 2: a result that changes one note is shown as a normal candidate
- [ ] T014 (AC-4) A regenerated region shows its seed, track and bars, and the seed gives the same notes again. What the person sees after regenerating a region: seed, track and bars; one button uses the shown seed again on the same region.
  - proof 1: seed, track and bars are shown and equal those of the stored job. Test gui.candidate.seed_scope_reproduces [planted: the start seed of the job is shown for every variant]
  - proof 2: using the shown seed again on the same version gives the same notes in the region [planted: another seed is used]

## Dependencies

T001-T003, then T004-T007.

## Implementation Strategy

Single story; offline; no provider.
