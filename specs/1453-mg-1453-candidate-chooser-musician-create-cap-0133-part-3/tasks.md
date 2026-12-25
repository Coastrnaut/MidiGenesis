---
description: "Task list for MG-1453 Section reorder candidate"
---

# Tasks: MG-1453 Section reorder candidate (CAP-0133 part 3)

**Tests**: required by the ledger acceptance.

**Feature CTest regex**: `^core\.candidate\.section_reorder_inverse$|^core\.r6_metamorphic_(transforms|inverse)$`

**Planted faults** (inside the test driver only):
- F1: the driver records main's head token and envelope bytes before and after each request; a route that commits the reorder on main fails it.
- F2: the driver removes one chord from a copy of the candidate's composition and runs the inverse comparison on that copy; the comparison must report differing SMF bytes (proves the byte check is live). A reorder that drops material fails the real comparison.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/reorder_candidate_check.cpp printing `reorder_candidate_check: OK`, modelled on tests/core_standalone/reimport_candidate_check.cpp
- [ ] T002 Register `core.candidate.section_reorder_inverse` in tests/candidate_comparison.cmake (link mg_core, PASS_REGULAR_EXPRESSION, TIMEOUT 300)

## Phase 2: Foundational

- [ ] T003 Move the internal `permutedSections` of src/analysis/metamorphic_relations.cpp to a public `mgl::permuteDocumentSections(const mgl::Document&, const std::vector<int>& perm)` in include/midigenesis/mgl/section_permutation.h and src/mgl/section_permutation.cpp; `analysis::reorderSections` calls it and keeps its first-fixed check (behaviour unchanged); re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - reorder candidate and inverse (P1)

**Goal**: a reorder candidate whose inverse restores the bytes. **Independent test**: `core.candidate.section_reorder_inverse`.

- [ ] T004 [US1] Add include/midigenesis/orchestration/reorder_candidate.h: `ReorderRequest {permutation}`, `ReorderCandidate {branch, revision, permutation, inverse, summary, plan "permuted"|"no plan"}`, `reorderSectionsCandidate(ws::WorkspaceService&, const ReorderRequest&)`, `inverseReorderCandidate(ws::WorkspaceService&, std::string_view branch)`
- [ ] T005 [US1] In src/orchestration/candidates/reorder_candidate.cpp validate: "size = section count, each index once" else `cand.reorder.permutation`; identity → `cand.reorder.identity`; plan present and its sections not one to one with `Composition::sections` → `cand.reorder.plan`
- [ ] T006 [US1] Apply the permutation as `arrange::previewSectionEdit` moves (`SectionOp::Move`, `ContentPolicy::FollowSection` for notes and harmony; for target i, move the section now holding `perm[i]` before position i) on a copy; any `section.*` refusal returns with nothing stored; permute the plan with `mgl::permuteDocumentSections`
- [ ] T007 [US1] Commit the result on a new draft branch from main named by `freeDraftBranchName(branches, "reorder/1")` (include/midigenesis/orchestration/reimport_candidate.h); record permutation and `analysis::invertPermutation(perm)` with the candidate; main never moves
- [ ] T008 [US1] `inverseReorderCandidate`: read the recorded inverse of the branch's candidate, apply T006-T007 from that branch's head
- [ ] T009 [US1] Driver: fixture with plan and five sections; permutations reversal, swap of 2 and 3, and one moving the first section; each: main unchanged, inverse candidate's plan canonical bytes and `writeSmf(compositionToSmf(c))` (include/midigenesis/midi/smf.h) equal the original's; identity, repeated index, missing index refused with nothing stored; locked section refused; song without plan works with `plan = "no plan"`; plan/section mismatch refused; mixed-metre move range refused (`section.meter_varies`); a fixture with a mid-song tempo change lists the tempo notice and its inverse still matches byte for byte; faults F1, F2

## Phase 4: Polish

- [ ] T010 Honesty-reasons and core-step-dropped rows if needed; interface index if the new `cand.reorder.*` codes are indexed
- [ ] T011 Run the feature regex through the test token

## Dependencies

T001-T003, then T004-T009 in order. T003 touches analysis code: the metamorphic tests are in the feature regex.

## Implementation Strategy

Single story; offline only.
