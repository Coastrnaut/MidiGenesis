# Outside converge: MG-1642

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (5)

Chains (grep over src/):
- "H" `midigenesis_ws studio history search` (src/cli/studio/studio_branch.cpp:740, cmdHistorySearch :446) -> HistoryIndex
  fills mergedVia (src/workspace/history_search.cpp:370-381) -> JSON `merged_via` per result (studio_branch.cpp:522-524) and
  `branch` (:490).
- "D" `studio branch diff --from <id|name> --to <id|name>` (studio_branch.cpp, the existing MG-377 command), `studio branch list`.
- songLabel / compareHistories (src/workspace/song_origin.cpp; include/midigenesis/workspace/song_origin.h:28, :35): called
  only by recoveryListing (src/workspace/recovery_listing.cpp:99, :103), which itself has no product caller (see MG-1643).
- mergeBaseReport (include/midigenesis/workspace/merge_bases.h:28): no caller outside its file.
The window commands are the GUI split MG-1642-gui (spec.md:178-179); the spec reads "the studio" as the command line plus
the core calls it uses (spec.md:22-23), but no command line command calls songLabel, compareHistories or mergeBaseReport.
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.cap_0230.ac01_search_names_change_source,
ac02_restored_copy_labelled, ac03_merge_reports_both_bases, ac05_compare_two_versions_by_id; core.workspace_version_diff_standalone,
core.r6_studio_branch, core.workspace_history_search_standalone.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 search result names its branch and every merge | H | backlog.cap_0230.ac01_search_names_change_source (library HistoryIndex); core.workspace_history_search_standalone; Passed | JSON `merged_via` not checked through the command | no |
| FR-002 song label Original / Restored copy of backup <id>, made <time> | not reached (songLabel only via recoveryListing, no product caller) | backlog.cap_0230.ac02_restored_copy_labelled; Passed | label text | yes (not reached) |
| FR-003 history comparison of copy and original | not reached (compareHistories, same) | backlog.cap_0230.ac02_restored_copy_labelled; Passed | n/a | yes (not reached) |
| FR-004 merge report names every candidate base | not reached (mergeBaseReport: no caller; the merge commands report the nearest base only) | backlog.cap_0230.ac03_merge_reports_both_bases; Passed | n/a | yes (not reached) |
| FR-005 compare exactly the two named versions | D | backlog.cap_0230.ac05_compare_two_versions_by_id (st::run of `studio branch diff --from --to`, compare_by_id_check.cpp:55, :136; unknown id refused); Passed | n/a | no |
| FR-006 naming versions and branch list unchanged | D | core.r6_studio_branch, ac05; Passed | n/a | no |
| FR-007 read only, no network/provider | H, D (read rows) | ac01..ac05 (store unchanged); Passed | n/a | no |
| SC-001 merged change names branch and 1 merge | H | ac01; Passed | n/a | no |
| SC-002 labels differ, exactly 2 versions only in the original | not reached | ac02; Passed | n/a | yes (not reached) |
| SC-003 criss-cross: 2 bases with both sides' changes | not reached | ac03; Passed | n/a | yes (not reached) |
| SC-004 versions 3 and 5 of 7 compared by id | D | ac05; Passed | n/a | no |

## Gaps
FR-002, FR-003, FR-004, SC-002, SC-003 (5): the restored-copy label, the history comparison and the all-bases merge report
are core functions with core tests only; no CLI command, MCP tool or window action calls them. Task T010 appended.
