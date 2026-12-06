# Tasks: Diversity-preserving candidate selection (MG-764, R6-095)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/archive-selection.md](contracts/archive-selection.md)

**Tests**: requested (test-first): `core.r6_auto_select_archive`, `core.r6_auto_select_guard`.

## Phase 1: Setup

- [X] T001 Bind MG-764 with `mg_ledger bind MG-764` (specs/764-mg-764-diversity-preserving-candidate-selection/started.json)

## Phase 2: Foundational

- [X] T002 Declare `ArchiveSettings` (size "1..16, default 4", lambda "0..1, default 0.7", threshold "0..1, default 0.6", optional recurrenceCeiling "0..1", greedy false), `ArchiveEntry`, `ArchiveRejection`, `ArchiveReport`, `validateArchiveSettings`, `buildArchive`, `ArchiveSelector` and the code constant `orch.auto.select.recurrence` in include/midigenesis/orchestration/autonomy_select.h
- [X] T003 Add `virtual std::optional<std::string> invalid() const` (default none) to `CandidateSelector` and refuse a selector's reason with `orch.auto.loop.options` ("selector: ...") in `validateLoopOptions` in include/midigenesis/orchestration/autonomy_loop.h and src/orchestration/autonomy_loop.cpp
- [X] T004 Add the shared pool builders (frozen songs realised at a seed, an exact copy under a new revision, a transposed copy, an empty-score candidate, a looping exploit whose bars repeat the first bars verbatim, hand-set evaluations) in tests/r6/autonomy/select/select_common.h

## Phase 3: User Story 1 - Keep distinct alternatives without losing the best (P1)

**Goal**: archive of up to 4 distinct songs, best feasible first. **Independent test**: `core.r6_auto_select_archive`.

- [X] T005 [US1] Write tests/r6/autonomy/select/select_archive_check.cpp (core.r6_auto_select_archive): pools with near-identical and transposed copies (SC-002), best also most similar (US1/2), tiers (US1/3), shuffled pools (SC-005), greedy flag (SC-004), unknown-similarity song not admitted, invalid settings reasons and loop refusal, empty pool, a frozen loop run with `archive` whose staged objective never gets worse, archive best = last staged, fallbacks reported (US1/6); register in tests/core/CMakeLists.txt
- [X] T006 [US1] Implement guard-free ordering (loopObjective, then revision), duplicate-revision merge, tiered MMR admission with all-voices fingerprints (cached per revision), threshold and size, greedy, `toJson` in src/orchestration/autonomy_select.cpp
- [X] T007 [US1] Implement `ArchiveSelector::select` (merge held archive, current and pool, pick the best when it is a pool candidate strictly better than current under the same order, reasons `better`/`not_better`/`guard`), `fallbacks()`, `lastReport()`, `invalid()` in src/orchestration/autonomy_select.cpp

## Phase 4: User Story 2 - The recurrence guard rejects looping exploits (P1)

**Goal**: the planted exploit is never kept or selected. **Independent test**: `core.r6_auto_select_guard`.

- [X] T008 [US2] Write tests/r6/autonomy/select/select_guard_check.cpp (core.r6_auto_select_guard): exploit with the top hard-check count and a ceiling rejected with `orch.auto.select.recurrence` and best non-exploit first (US2/1), pool of only the exploit keeps current with `guard` (US2/2), unknown recurrence with a ceiling rejected (US2/3), loop-flagged candidate rejected without a selector ceiling (US2/4), exploit in every archive mode (greedy too); register in tests/core/CMakeLists.txt
- [X] T009 [US2] Implement the recurrence guard (guard flag; ceiling with unknown or higher exact recurrence) ahead of ordering in src/orchestration/autonomy_select.cpp

## Phase 5: Polish

- [X] T010 Reconfigure (`cmake --preset windows-msvc-ninja`), build Release through the build token, count check `ctest -N -R ^core\.r6_auto_select_` = 2, run both tests and the other `^core\.r6_auto_` tests
- [X] T011 Copy the contract to docs/lab/engineering/rounds/round6/contracts/autonomy-archive-selection.md (kept in sync) and write evidence (ctest logs) to .autonomy/evidence/MG-764/
- [X] T012 Honesty and pins: confirm the two new PASS_REGULAR_EXPRESSION programs are covered by the honesty `test-runners` check and no new hash literal needs a pins class (tests/core/CMakeLists.txt)

## Dependencies

T001 -> T002/T003 -> T004 -> US1 (T005 -> T006 -> T007) -> US2 (T008 -> T009) -> T010..T012. US2's test reuses
T004 and the archive of US1; T009 lives in the same source as T006/T007, so they run in sequence.

## Parallel examples

T003 (loop files) and T004 (test header) touch different files and can run together after T002. T005 and T008 are
separate test files and can be written together.

## Implementation strategy

MVP = US1 (archive with best first and distinctness). US2 adds the guard; both are P1 and land together before the
single Release run.

## Phase 6: Convergence

- [X] T013 State in spec FR-001/FR-008 and the Edge Cases that, inside the loop's selector, the current song goes first among candidates with an equal objective (before the revision tie-break), so a tie never displaces it, as src/orchestration/autonomy_select.cpp and the contract do per FR-008 (partial)
