# Tasks: MG-3016 Album repairs named with score before, after and difference

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/album-repair-entry.md](contracts/album-repair-entry.md)

**Tests**: requested (FR-006, SC-001..SC-003).

**CTest regex** (feature and touched areas):
`^(core\.album_repair_report_(entries|planted)|core\.r6_auto_album_(loop|locality)|core\.album_order_log|cli\.r6_auto_album|cli\.auto_album_saves_album|governance\.(interface_index|r6_test_honesty))$`

**Planted faults** (each must make `core.album_repair_report_planted` report a rejection; one edit of a real entry each):
- PF-1: the accepted relation entry with `name` removed while `code` is "auto.album.relation".
- PF-2: the accepted entry with `score_difference.satisfied` changed by one.
- PF-3: the held_broken entry with `kept` set to "after".

## Phase 1: Setup

- [ ] T001 Read src/composer/autonomous_album.cpp lines 89-99 (`satisfiedCount`, `betterScore`), 136-166 (`AlbumRepair::toJson`, `AlbumRun::toJson`), 509-540 (`CheckState`, check records) and 560-655 (the pass loop), and tests/r6/autonomy/album/album_loop_common.h, auto_album_locality_check.cpp lines 118-180 (seam, held-break and locks albums)

## Phase 2: Foundational

- [ ] T002 Add to `AlbumRepair` in include/midigenesis/composer/autonomous_album.h: `int satisfiedBefore = 0; int faultsBefore = 0; std::optional<int> satisfiedAfter, faultsAfter;` and `Json resultJson() const;` with a comment naming MG-3016; leave `toJson()` as it is (it feeds the decision log; FR-005)

## Phase 3: User Story 1 - See what a repair did to the album score (P1)

**Goal**: every `repairs` entry of the album run result names its fault and gives score before, after, difference and kept.

**Independent Test**: `core.album_repair_report_entries` on the seam (accepted), held-break (held_broken) and t1+t2 locked (lock) albums.

- [ ] T003 [US1] In src/composer/autonomous_album.cpp, right after `rep.pass = pass;` (line ~577), set `rep.satisfiedBefore = current.satisfied; rep.faultsBefore = static_cast<int>(current.faults.size());` so every entry, lock and nothing-repairable included, carries the before score
- [ ] T004 [US1] In the same pass, after `rep.reason` is decided (line ~636), set `satisfiedAfter`/`faultsAfter` from `after.value()` only when `candidate[i]` is set ("set only when a candidate was checked (not for lock, not for \"no target\", not for `!candidate[i]`)" — data-model.md); do not change `rev` or the `record("album_repair", ...)` call
- [ ] T005 [US1] Implement `AlbumRepair::resultJson()` in src/composer/autonomous_album.cpp: `toJson()` plus `name` = `orch::failureCode(code)->meaning` when `code` is not empty ("absent when `code` is \"\""), `score_before` {satisfied, faults}, and only with a candidate `score_after`, `score_difference` (after minus before for each) and `kept` ("after" when accepted, else "before")
- [ ] T006 [US1] Add `Json AlbumRun::resultJson() const` (header and src/composer/autonomous_album.cpp): `toJson()` with `repairs` rebuilt from `r.resultJson()`; leave `AlbumRun::toJson()` unchanged because it is the `album_stop` record body (lines 430-435); in src/cli/studio/studio_auto.cpp line ~871 use `run.value().resultJson()`
- [ ] T007 [US1] In src/cli/studio/studio_auto.cpp `kAlbumOutput` (line ~894) give the `repairs` items a description naming `name`, `score_before`, `score_after`, `score_difference`, `kept` (MG-3016, keys only added); schema id stays `mg.auto.album_run/1`
- [ ] T008 [US1] Create tests/r6/autonomy/album/album_repair_report_check.cpp (core, offline and mock only, 0 USD) with case `entries`: builds the seam-with-scripts, held-break and t1+t2-locked albums through album_loop_common.h as the locality test does; for each entry of `AlbumRun::resultJson()["repairs"]` asserts SC-001: `score_before.satisfied`/`score_after.satisfied` equal `satisfied_before`/`satisfied_after` of the matching `album_repair` decision log step (same pass), `score_before.faults` equals the fault count of the latest `album_check` record before that pass, the accepted entry's `score_after.faults` equals the fault count of the `album_check` record written after it, `score_difference` = after minus before, `kept` per FR-004, `name` equals the taxonomy meaning; the lock entry has `score_before` and no `score_after`, `score_difference`, `kept`
- [ ] T009 [US1] Add case `planted` to the same file: a checker function (the rules of T008 against the log) passes on the real result and rejects PF-1, PF-2 and PF-3, each made by one edit of a copy of the real result JSON; print "album_repair_report planted: OK" only when 3 of 3 are rejected
- [ ] T010 [US1] Register in tests/core/CMakeLists.txt after `core.r6_auto_album_locality` (line ~1796): `mg_test_program(mg_core_tests album_repair_report_check ...)`, `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags`, and `core.album_repair_report_entries` / `core.album_repair_report_planted` with PASS_REGULAR_EXPRESSION "album_repair_report <case>: OK" and TIMEOUT 300
- [ ] T015 [US1] In tests/r6/autonomy/album/auto_album_cli.cmake (`cli.r6_auto_album`) read name, kept and a better score from the command's own answer for the seam album (FR-001, FR-003, FR-004)
- [ ] T011 [US1] Add the reviewed entry for album_repair_report_check to tests/r6/end_user_paths/honesty-reasons.json

## Phase 4: Polish

- [ ] T012 Rerun the album loop rerun case (core.r6_auto_album_loop): record steps byte-identical, `album_stop` record unchanged, result JSON identical except the added keys (SC-003)
- [ ] T013 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if `governance.interface_index` reports the changed output schema text, and commit it with T007
- [ ] T014 Run the CTest regex above through the build and test tokens; all pass

## Dependencies

T001 → T002 → T003, T004 → T005 → T006 → T008 → T009 → T010, T011 → T012..T014. T007 is independent after T002 [P with T003..T006].

## Implementation Strategy

One story, about 1.5-2 hours, no split. MVP = T002..T010.
