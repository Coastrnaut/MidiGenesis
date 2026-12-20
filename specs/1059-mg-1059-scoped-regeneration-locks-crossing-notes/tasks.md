# Tasks: Scoped regeneration with locks, crossing notes, stale revision refusal and determinism (MG-1059)

**Input**: Design documents from `specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/regen-scope.md, quickstart.md
**Tests**: requested (spec Independent Tests, constitution V test-first); hand-written expectations before code.
**Gate for implementation**: the lead's word that MG-1030 and MG-1054 are converged.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Merge origin/round8/mg-1028-1030-split (MG-1030) into round8/mg-1059-1071-regen in one go, commit the merge at once, push
- [X] T002 Merge origin/round8/mg-1054-1058-findings (MG-1054) into the branch in one go, commit at once, push; confirm include/midigenesis/analysis/findings.h exists
- [X] T003 Re-run `cmake --preset windows-msvc-ninja` (through the msvc_env wrapper) and build `agent-ninja-release` through the build token; record the baseline in the slot log

## Phase 2: Foundational (blocking all stories)

- [X] T004 Declare `RegenScope`, extended `RegenReport` (removed, added, shortenedForCollision, leftOutForCollision, clippedAtEnd, strategies, eventHash, scope, log), `StrategyOrigin`, `ResolvedStrategy`, `ScopedProposal`, and the functions of contracts/regen-scope.md in include/midigenesis/generators/edit.h
- [X] T005 Implement `canonicalEventHash(c, tracks={})` in src/generators/edit.cpp: per track ascending id, `track <id>` then `<start> <duration> <pitch> <velocity>` sorted, ids excluded, LF-joined, sha256Hex
- [X] T006 Create tests/regen_scope.cmake (mg_test_program pattern, `core.regen_scope_standalone`, `core.regen_scope_oracle` via the mg_oracle_smf driver) and include it from tests/CMakeLists.txt
- [X] T007 Create tests/core_standalone/regen_scope_check.cpp skeleton with fixture builders (4-bar Lead/Bass/Drums/Chords song at 480 PPQ with a locked bass note, a locked bar-6 chord, a notes region lock and a crossing note into bar 5) printing `regen_scope_check: OK`

## Phase 3: User Story 1 - locks and outside notes stay exact (P1)

**Goal**: regenerating bars 5-8 changes nothing outside scope or under any lock. **Independent test**: product check plus oracle diff, planted one-tick change refused.

- [X] T008 [US1] Write the AC01 cases first in tests/core_standalone/regen_scope_check.cpp: outside and locked events identical (canonical hash of protected set), planted one-tick outside change refused with `regen.outside_scope` and the MG-1054 location text, locked track and unreadable region lock refused `regen.locked`
- [X] T009 [P] [US1] Write tests/core_standalone/regen_scope/RegenScopeOracle.cmake: export base and result .mid, run `mg_oracle_smf --tuples` on both, require equal tuples outside [a, b) and on locked notes (FR-014: oracle output and hand expectations only)
- [X] T010 [US1] Implement validation-first `regenerateRegion` on a copy in src/generators/edit.cpp: bad region, no/unknown/locked track, `regionLocksOf` error -> `regen.locked` (fail closed), protected set (outside onset, note lock, notes-kind region lock, `lockedSectionRegions`), assign only after the post-check
- [X] T011 [US1] Implement `checkScopedResult(before, after, scope, extraProtected)` in src/generators/edit.cpp with `regen.lock_violation` / `regen.outside_scope` and `analysis::locateNotes` + `locationText`
- [X] T012 [US1] Build and run `core.regen_scope_standalone` and `core.regen_scope_oracle` through the test token; fix until green

## Phase 4: User Story 2 - crossing notes and collisions (P1)

**Goal**: notes crossing the edges and same-pitch collisions follow one rule. **Independent test**: hand-written boundary golden.

- [X] T013 [US2] Hand-write tests/core_standalone/regen_scope/boundary_golden.txt (retained crossing note, fresh notes shortened when >= 30 ticks remain, left out otherwise, fresh-fresh case, clip at b) before code
- [X] T014 [US2] Add the AC02 case to tests/core_standalone/regen_scope_check.cpp comparing the result's boundary events and report counts with the golden; export the AC02 result and run the T009 oracle driver with `--spans` (0 overlapping same-pitch pairs, SC-002)
- [X] T015 [US2] Implement the collision rule and counts (shortenedForCollision, leftOutForCollision, clippedAtEnd) in src/generators/edit.cpp
- [X] T016 [US2] Run the targeted tests through the test token; fix until green

## Phase 5: User Story 3 - stale proposal refused (P1)

**Goal**: a proposal made on an old version is refused, nothing written. **Independent test**: memory workspace, edit between propose and accept.

- [X] T017 [US3] Add AC03 cases to tests/core_standalone/regen_scope_check.cpp: accept on current head succeeds; accept after another commit refused `ws.service.stale` with "; regenerate on the current version", head unchanged; out-of-scope planted result refused `ws.service.out_of_scope`; no automatic retry
- [X] T018 [US3] Implement `proposeRegeneration` and `makeScopedProposal` in src/generators/edit.cpp
- [X] T019 [US3] Create include/midigenesis/workspace/scoped_accept.h and src/workspace/scoped_accept.cpp (`scopedChangeRequest` with baseToken and DeclaredScope, `acceptScopedProposal`); add the source to the workspace target
- [X] T020 [US3] Run the targeted tests through the test token; fix until green

## Phase 6: User Story 4 - determinism and stored strategy (P2)

**Goal**: equal inputs give equal hashes; unknown recorded engine refused. **Independent test**: two runs, same hash; different seed counted.

- [X] T021 [US4] Add AC05 cases to tests/core_standalone/regen_scope_check.cpp: same seed -> equal eventHash 2 of 2; different seed -> diversity count without ranking; unknown recorded engine -> `regen.unknown_stored_strategy`
- [X] T022 [P] [US4] Add the unknown-recorded-engine case to tests/unit/test_edit.cpp
- [X] T023 [US4] Implement `inScopeDifference(a, b)` (symmetric multiset difference of in-scope notes by start, duration, pitch, velocity; same base and scope required; no ranking) and `resolveStoredStrategy` (explicit / recorded / role default; no silent substitution) and report strategies + eventHash in src/generators/edit.cpp
- [X] T024 [US4] Run the targeted tests through the test token; fix until green

## Phase 7: Polish & cross-cutting

- [X] T025 Keep callers unchanged: src/gui/mainwindow.cpp regenerateSelection and the nativeVariantGenerator (src/orchestration/variants/ after MG-1030) surface the new codes; message text only; record in the evidence log that the role-default engine substitution of src/generators/edit.cpp is gone and no caller substitutes an engine (SC-005)
- [X] T026 Parity run (FR-010, SC-006): `unit.edit`, variant and studio regeneration tests, governance.r8_module_edges (no new edge; with the mg_core Qt-free configure check this also covers FR-012), `governance.r8_musical_baseline` (MG-1010 cases, SC-006); save evidence/parity-ctest.log
- [X] T027 Save evidence/regen-scope-ctest.log (targeted run output) in this feature folder
- [X] T028 Run `^(governance|docs)\.` through the test token (known integ failures excepted) and the touched-area tests

## Dependencies

T001-T003 -> T004-T007 -> US1 (T008-T012) -> US2 (T013-T016) -> US3 (T017-T020) -> US4 (T021-T024) -> Polish. US2..US4 reuse the
copy-and-post-check path from US1. MG-1060, MG-1061, MG-1070 and MG-1071 depend on T018/T019.

## Parallel examples

- T009 (oracle driver) beside T008 (product cases); T022 (unit test) beside T021.

## Implementation strategy

MVP = US1 (locks and outside exactness); then US2, US3, US4 in order; each ends with a green targeted run and a commit.

## Phase 8: Research rulings 2026-12-10 section 21 (a7 item 2; branch round8/r8-rulings-a5a7)

- [X] T029 (FR-009a) In `src/generators/edit.cpp` `resolveStoredStrategy`, treat the closed sentinel list `import`, `pipeline` (`isEngineSentinel`, declared in `include/midigenesis/generators/edit.h`) as no recorded engine: role default with `ResolvedStrategy::trackOrigin` set and the text "role default (track origin: <sentinel>)"; keep `regen.unknown_stored_strategy` for every other unknown engine
- [X] T030 (FR-009a) Planted cases: `tests/core_standalone/regen_scope_check.cpp` AC05 (both sentinels resolve to the role default with the origin in the report and log, and give the same event hash as a track with no recorded engine; `no_such_engine` stays refused) and `tests/unit/test_edit.cpp` (sentinel lead track -> "contour_arch (role default (track origin: <sentinel>))"; `retired_engine` stays refused)
- [x] T031 Update `contracts/regen-scope.md` with the sentinel rule and the role-default table; run the targeted regen tests, `unit.edit` and `^(governance|docs)\.` through the test token - contract edit done in 6a1c52bb9 (checked against `src/generators/edit.cpp` 2026-12-12); gate 20261212T070549Z at 5bb6d3c08, which contains it, passed core.regen_scope_standalone, core.regen_scope_oracle, test_edit and the governance and docs tests; the lead ticks this

## Phase 9: Convergence

- [ ] T032 Verify `RegenTrackReport.crossingKept` lists the kept notes that start before the scope and sound into it (Lead note at 7440; none on Bass or Drums; the in-scope 7680 note not listed) in case ac01 of `tests/core_standalone/regen_scope_check.cpp` per amendment 001 / CX014-0085 (partial)
- [ ] T033 Verify `regen.unknown_strategy` and `regen.unknown_stored_strategy` keep their codes and offer "choices for <role>: <role default> (role default)" plus at most five strategies, in case ac05, per amendment 001 / RR22-0002 (partial)
- [ ] T034 Run `core.regen_*`, `core.motif_continuity`, `core.region_context_standalone`, `evidence.kit_regen_arms` and `evolution.scoped_request` (the request bytes are unchanged) through the test token per amendment 001 (partial)
