# Converge MG-4149
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points: (W) studio tab "Compose with AI" (`src/gui/studio_shell.cpp:1214-1219`: `AiSongFlow` with `setSettingsFile`) -> ask
`AiSongFlow::askForPlan` `src/gui/ai_song_flow.cpp:171` -> :216-223 `ws::readNameList(settingsFile)` -> `planner_->setArtistDenyList`
-> `SongSessionPlanner` check `src/orchestration/llm_song_plan.cpp:1024` -> `checkLlmPlanReply` :706 `scanPlanForArtists`
(`src/orchestration/plan_artist_scan.cpp`); repair field: `checkRepair` :356-359, `saveRepair` :362-374 (`repairCheckOptions` llm_song_plan.cpp:680).
(C) `studio song create` (`src/cli/studio/studio_song.cpp:1158` command) -> :612-625 `ws::readNameList()` -> `planner.setArtistDenyList`.
Reader: `src/workspace/name_list.cpp:22-70`. All tests below are tier_gate and Passed in test-product.log: `ai.name_list` #4171,
`cli.studio_song_name_list` #3238, `test_refused_plan_view` #1766, `ai.plan_artist_scan` #4170, `ai.long_plan_outline` #4076, `cli.consent_place` #3421.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | `name_list.cpp` place order (settings file beside, `MIDIGENESIS_NAME_LIST`, settings folder); W passes the settings file, C the default | `ai.name_list` (order, `none`), `cli.consent_place` (Passed) | docs/cli/README.md:3725 ("the file that `MIDIGENESIS_NAME_LIST` names (`none`: no list)"); not checked by a test | - |
| FR-002 | W `ai_song_flow.cpp:216-223` read at each ask; C `studio_song.cpp:612-625` before `planner.begin` :631; repair turns use `artistDenyList_` (llm_song_plan.cpp:1024,1219) | `cli.studio_song_name_list` (refused twice, 2 calls), `test_refused_plan_view` `listedNameIsRefusedAndRepaired` (Passed) | - | - |
| FR-003 | `checkLlmPlanReply` llm_song_plan.cpp:706 -> `plan.artist_reference` | `cli.studio_song_name_list`, `test_refused_plan_view` (no plan to approve) (Passed) | `plan.artist_reference` with its line (both tests) | - |
| FR-004 | `checkRepair`/`saveRepair` ai_song_flow.cpp:356-374 read the list anew | `test_refused_plan_view` (unchanged text refused, clean text accepted) (Passed) | "The repaired plan was not saved: %1" (:371; `test_refused_plan_view` `unreadableListStopsQuestionAndRepair`) | - |
| FR-005 | `name_list.cpp:50-66` causes; W :218-220 stops before the request; C :613-622 exit before `begin` (also `--dry-run`, `--fallback offline`) | `ai.name_list` (each cause, 256 KiB edge), `cli.studio_song_name_list` (exit 5, 0 calls, no recorded request), `test_refused_plan_view` (0 calls, path in status) (Passed) | "Nothing was asked: %1" (`ai_song_flow.cpp:219`; `test_refused_plan_view`:281); "it is larger than 256 KiB", "it is not plain UTF-8 text (save it as UTF-8)" (`ai.name_list`); `studio.validation.name_list` (`cli.studio_song_name_list`) | - |
| FR-006 | only the count leaves the reader (`names_checked`, `namesNote`) | `cli.studio_song_name_list` (other names in no project file, export, output or request; control), `test_refused_plan_view` (window folder search with control, T023) (Passed) | - | - |
| FR-007 | W `ai_song_flow.cpp:222,251` status note; C `studio_song.cpp:624,754` `names_checked`, schema :1110 | `test_refused_plan_view`:217, `cli.studio_song_name_list`:202,225 (Passed) | "%1 name(s) of your list are checked." (`test_refused_plan_view`:217) | - |
| FR-008 | `plan_artist_scan.cpp` decoding the neighbour character | `ai.plan_artist_scan` (accented word, curly quotes, long dash, CJK) (Passed) | - | - |
| FR-012 | `plan_artist_scan.cpp:53-58` (no-break space, underline), :61-77,97 (apostrophes) | `ai.plan_artist_scan` lines 110-117 (Zorblax_Quintet, no-break space, curly apostrophe; built-in phrases unchanged) (Passed) | - | - (code and test present; tasks.md T024 is unticked, its planted run is under SC-005) |
| FR-009 | `name_list.cpp` no file at the usual place: `present=false`, no message; empty list to the planner | `cli.studio_song_name_list` (no list: accepted, no `names_checked`) (Passed) | - | - |
| FR-010 | `long_plan.cpp:183` passes `options.artistDenyList`; but `planByOutline` has no caller in src/ (only tests/mgl/long_plan_outline_check.cpp) | `ai.long_plan_outline` :168-173 (Passed) | - | not reached: no product entry point makes a multi-step plan, so the list is only handed over in the test |
| FR-011 | invented names (Zorblax Quintet, Quib Ferro, Vel) in the tests and docs | by reading | - | - |
| SC-001 | as FR-002/FR-003 | `cli.studio_song_name_list`, `test_refused_plan_view` (Passed) | - | - |
| SC-002 | as FR-005 | `cli.studio_song_name_list` (0 calls, no recorded request), `test_refused_plan_view` (0 calls) (Passed) | - | - |
| SC-003 | as FR-006 | `cli.studio_song_name_list`, `test_refused_plan_view` (Passed) | - | - |
| SC-004 | existing checks | `ai.plan_artist_scan` (built-in phrases), `test_refused_plan_view` MG-624 journey, `ai.long_plan_outline` (Passed) | - | - |
| SC-005 | planted faults of US1-US4 (list not handed over; repair without it; unreadable counts as empty; reason quotes the list) and FR-012's planted patch | the tests hold controls only; tasks.md T022 and T024 (try each planted fault) are unticked and no result is recorded | - | not in the gate: the planted-fault runs are not recorded |

## Gaps
1. FR-010: `planByOutline` (src/orchestration/long_plan.cpp:73) has no product caller, so the list reaches a multi-step plan only in
   `ai.long_plan_outline`. Appended as T025 (Phase 9: Convergence).
2. SC-005: the planted-fault runs of T022 (T006, T007, T013, T016, T017, T019) and T024 (FR-012) have no recorded result; both tasks are
   already open in tasks.md, so no new task was added for them.
