# Tasks: Change source, restored-copy label, merge bases, compare by id (MG-1642)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/history-and-merge.md
**Feature test regex**: `^backlog\.cap_0230\.ac0[1235]_` (four tests:
`backlog.cap_0230.ac01_search_names_change_source`, `backlog.cap_0230.ac02_restored_copy_labelled`,
`backlog.cap_0230.ac03_merge_reports_both_bases`, `backlog.cap_0230.ac05_compare_two_versions_by_id`).
Reruns: `^core\.workspace_history_search_standalone$|^core\.workspace_version_diff_standalone$|^core\.r6_studio_branch$|^test_workspace_restore$`.
**Planted faults** (each must fail its test): (a) `mergedVia` left empty → ac01; (b) carry rule ignores the first parent
→ a direct main change gets a merge link (ac01); (c) `extend` does not refresh `mergedVia` → a merge added after the
build is missing (ac01); (d) the label ignores the restored event → both "Original" (ac02); (e) `mergeBases` returns
only `nearestCommonAncestor` → 1 base on the criss-cross (ac03); (f) the incoming side's diff dropped → ac03; (g) the
`to` side resolved to the branch head instead of the given id → ac05.
**Split** (withdrawn 2026-12-23, reader aa4d: one id builds all; MG-1642b below means MG-1642, MG-1643b means MG-1643; was): MG-1642 = T001, T005-T009 (AC-3, AC-5); MG-1642b = T002-T004 (AC-1, AC-2);
MG-1642-gui (studio window slot) for the display. **Song kinds**: workspace songs only.

## Phase 1: Setup

- [X] T001 (the code written from it builds, g7-build7.log) Re-read `include/midigenesis/workspace/history_search.h` (`HistoryEntry`, `HistoryIndex::build/extend`),
  `revision_graph.h` (`isAncestor`, `nearestCommonAncestor` :56), `version_diff.h` (`resolveVersionRef` :104,
  `diffVersions` :107), `src/workspace/restore.cpp` :222-238 (restored event payload) and
  `tests/cli/studio/branch/studio_branch_core_check.cpp` (in-process studio calls); no changes.

## Phase 2: User Story 1 - search names where a change came from (P1)

- [X] T002 [US1] (built, g7-build7.log; backlog.cap_0230.ac01 passed, g7-final-2.log) In `include/midigenesis/workspace/history_search.h` add `struct MergeLink` and
  `HistoryEntry::mergedVia` ("ascending sequence, empty for versions never merged"); in `src/workspace/history_search.cpp`
  fill it in `build` and recompute it for every indexed entry in `extend`, by the carry rule of research R1.
- [X] T003 [US1] (backlog.cap_0230.ac01_search_names_change_source passed, g7-final-2.log) Write `tests/core_standalone/change_source_check.cpp` (MemoryWorkspaceStore): main v1-v3; draft "B"
  from v2 with bass change b1; merge B into main (M); search by instrument "Bass" → b1's entry has branch B and
  `mergedVia == {M on main}`; a direct main change has no link; merge main into an alternative then into main again →
  two links in order; archive B → B still named, marked archived;
  when the MG-389 history cleanup removes branch B, B is still named and marked removed; `index.extend` after a new merge equals a rebuild; the store's history size and event count are unchanged by the
  searches.
  Register in `tests/workspace_alternatives.cmake` after the MG-387 block as
  `backlog.cap_0230.ac01_search_names_change_source` (`mg_test_program`, link `mg_core`, `mg_apply_flags`,
  PASS_REGULAR_EXPRESSION `change_source_check: OK`, TIMEOUT 300).

## Phase 3: User Story 2 - restored copy labelled and comparable (P2)

- [X] T004 [US2] (backlog.cap_0230.ac02_restored_copy_labelled passed offscreen, g7-final-2.log) Create `include/midigenesis/workspace/song_origin.h` / `src/workspace/song_origin.cpp` with `SongLabel`,
  `songLabel(StoreReader&)` and `compareHistories(...)` exactly as data-model.md (error `ws.compare.unrelated`); write
  `tests/workspace_qt/test_restored_copy_label.cpp` (real SQLite: create, back up, restore as new, 2 more edits on the
  original): labels "Original" vs "Restored copy of backup <id>, made <time>"; comparison lists every shared version once
  and exactly the 2 new versions as only-first; a never-restored song is "Original"; a second song with another id →
  `ws.compare.unrelated`; label and comparison leave both songs' history and events unchanged; restoring a backup of the restored copy appends ", from a restored copy". Register in
  `tests/workspace_saving.cmake` with `mg_add_qtest(mg_qt_tests test_restored_copy_label ...)`, link
  `mg_workspace_qt Qt6::Sql`, and `add_test(NAME backlog.cap_0230.ac02_restored_copy_labelled COMMAND mg_qt_tests
  test_restored_copy_label)` with the ENVIRONMENT of the test that `mg_add_qtest` made (PATH, QT_QPA_PLATFORM=offscreen,
  QT_PLUGIN_PATH) and TIMEOUT 300.

## Phase 4: User Story 3 - merge reports every base (P1)

- [X] T005 [US3] (built, g7-build7.log; two bases found in backlog.cap_0230.ac03, g7-final-2.log) Add `RevisionGraph::mergeBases(a, b)` to `include/midigenesis/workspace/revision_graph.h` and
  `src/workspace/revision_graph.cpp` (research R2; "ascending sequence; empty when unrelated or a node is absent").
- [X] T006 [US3] (backlog.cap_0230.ac03_merge_reports_both_bases passed, g7-final-2.log) Create `include/midigenesis/workspace/merge_bases.h` / `src/workspace/merge_bases.cpp` with `BaseChanges`,
  `MergeBaseReport`, `mergeBaseReport(service, currentRef, incomingRef)` (per base `diffVersions(base, current)` and
  `diffVersions(base, incoming)`; no base → `ws.merge.unrelated`).
- [X] T007 [US3] (backlog.cap_0230.ac03_merge_reports_both_bases passed after the test gave each bar's note its own id, d2506a86e3; g7-final-2.log) Write `tests/core_standalone/merge_bases_check.cpp`: simple fork → 1 base equal to
  `nearestCommonAncestor`, both diffs non-empty; criss-cross (X and Y fork from v1, each merges the other's first change)
  → 2 bases ascending, each with both sides' non-empty diffs; two unrelated roots → `ws.merge.unrelated`; nothing
  written (history size unchanged). Register in `tests/workspace_alternatives.cmake` as
  `backlog.cap_0230.ac03_merge_reports_both_bases` (pass text `merge_bases_check: OK`, TIMEOUT 300).

## Phase 5: User Story 4 - compare two chosen versions (P1)

- [X] T008 [US4] (backlog.cap_0230.ac05_compare_two_versions_by_id passed with a well-formed unknown id, d2506a86e3; g7-final-2.log) Write `tests/core_standalone/compare_by_id_check.cpp` (links `mg_studio_cli mg_core`, same in-process
  pattern as `studio_branch_core_check.cpp`): 7 versions; `nameVersion(v5, "first chorus")`; `branches()` lists main;
  `diffVersions(v3id, v5id)` → `fromHash`/`toHash` equal v3's and v5's content hashes and differ from v7's; by name
  "first chorus" equals by id; `studio branch diff --from <v3> --to <v5> --json` reports the same hashes; an unknown id is
  refused naming it (no result with v7); history size unchanged. Register in `tests/core/CMakeLists.txt` beside `core.r6_studio_branch` as
  `backlog.cap_0230.ac05_compare_two_versions_by_id` (pass text `compare_by_id_check: OK`, TIMEOUT 300).

## Phase 6: Polish

- [X] T009 (built, g7-build7.log; four feature tests passed, g7-final-2.log; core.workspace_history_search_standalone, core.workspace_version_diff_standalone, core.r6_studio_branch and test_workspace_restore passed, g7-regress.log; plants (a)-(g) each turned a test red, g7-plants.tsv; honesty list covers the programs; governance.interface_index passed, g7-gov.log) Re-configure, build `mg_core_tests` and `mg_qt_tests`, run the feature regex and the reruns; apply planted
  faults (a)-(g) one at a time and confirm each fails; add the honesty-reasons entries
  (`tests/r6/end_user_paths/honesty-reasons.json`) and run `^governance\.(interface_index|r6_test_honesty)$`.

## Dependencies

T001 first. US1 (T002-T003), US2 (T004), US3 (T005-T007) and US4 (T008) touch disjoint files except the shared
`tests/workspace_alternatives.cmake` (T003, T007: append in that order). T009 last.

## Parallel opportunities

T004 [US2] and T008 [US4] can run beside T002-T003 and T005-T007 (different files).

## Implementation strategy

MVP is MG-1642 proper (US3 and US4, the named fails "one base hidden" and "compare uses newest"); MG-1642b (US1, US2)
follows; then the GUI split.

## Phase 7: Convergence

- [ ] T010 Reach songLabel and compareHistories (include/midigenesis/workspace/song_origin.h:28, :35) and mergeBaseReport (include/midigenesis/workspace/merge_bases.h:28) from a product entry point (a studio command line command, as spec.md:22-23 reads "the studio", or the window commands of MG-1642-gui) with a registered tier_gate test through that entry point, per FR-002, FR-003, FR-004, SC-002, SC-003 (missing)

## Gate 4c review (2026-12-25)

- T010 open: songLabel, compareHistories and mergeBaseReport have no product entry point with a tier_gate test yet (unbuilt work).
