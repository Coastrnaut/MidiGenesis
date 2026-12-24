# Outside converge: MG-1643

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (6)

Chains found (grep over src/):
- "H" `midigenesis_ws studio history search` (row src/cli/studio/studio_branch.cpp:740-756) -> cmdHistorySearch (:446) ->
  historyFacts (src/workspace/history_search.cpp:219) -> detectSectionMoves (:238) and sectionMoveText (:241) -> JSON
  `section_moves` (studio_branch.cpp:534-536).
- "P" `midigenesis patch` (src/cli/mgl_cli.cpp cmdPatch :860) -> mgl::applyTransaction (:886; src/mgl/transaction.cpp:601
  collects droppedOverlaps, cleared on refusal :605) -> receipt `droppedOverlaps` (mgl_cli.cpp:913-924).
- recoveryListing (src/workspace/recovery_listing.cpp:48), recordLastBranch and reopenBranch (src/workspace/last_branch.cpp:11,
  :20): no caller outside their own files. The window display is the GUI split MG-1643-gui (spec.md:181); no CLI or MCP form.
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.cap_0231.ac01_recovery_listing, ac02_last_branch_explicit,
ac03_section_move_one_change, ac04_replace_region_reports_dropped; core.workspace_history_search_standalone,
test_mgl_transaction, test_workspace_restore.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 recovery lists original + restored copies | not reached (recoveryListing has no product caller) | backlog.cap_0231.ac01_recovery_listing; tier_gate; Passed | n/a | yes (not reached) |
| FR-002 recovery never changes original or copy | not reached | backlog.cap_0231.ac01_recovery_listing (hashes); Passed | n/a | yes (not reached) |
| FR-003 reopen reports the last viewed branch | not reached (reopenBranch/recordLastBranch: no caller) | backlog.cap_0231.ac02_last_branch_explicit; Passed | "Opened on <name> (last viewed)" not shown by any product path | yes (not reached) |
| FR-004 reopen changes no head, applies no candidate | not reached | backlog.cap_0231.ac02_last_branch_explicit; Passed | n/a | yes (not reached) |
| FR-005 section move = one move per section in history | H | backlog.cap_0231.ac03_section_move_one_change (library historyFacts through history_search.h, section_move_history_check.cpp:19); core.workspace_history_search_standalone; tier_gate; Passed | sectionMoveText sentence; checked at library level, not through the command | no |
| FR-006 region replacement reports dropped notes | P | backlog.cap_0231.ac04_replace_region_reports_dropped (applyTransaction, replace_region_dropped_check.cpp:82; dry run and refusal list nothing); tier_gate; Passed | receipt `droppedOverlaps`; library level | no |
| FR-007 stored songs/patches replay unchanged | P, H | test_mgl_transaction, backlog.cap_0231.ac04 (score equals today's); tier_gate; Passed | n/a | no |
| SC-001 listing 2 entries, backup id | not reached | ac01; Passed | n/a | yes (not reached) |
| SC-002 reopen reports draft D, heads unchanged, 1 candidate pending | not reached | ac02; Passed | n/a | yes (not reached) |
| SC-003 1 move, 0 note changes | H | ac03; Passed | n/a | no |
| SC-004 exactly 1 dropped note, score unchanged | P | ac04; Passed | n/a | no |

## Gaps
FR-001..FR-004, SC-001, SC-002 (6): the recovery listing and the explicit last-branch reopen exist only as core functions
proven by core tests; no CLI command, MCP tool or window action calls them (the window is MG-1643-gui). Task T009 appended.
FR-005 and FR-006 are reached through `studio history search` and `midigenesis patch`; their tests run the library under
those commands, not the commands' JSON (not counted as gaps).
