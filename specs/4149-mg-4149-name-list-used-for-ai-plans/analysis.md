# Convergence: MG-4149

Judged by reading. Nothing was compiled or run; every "test" below still has to pass (tasks T021 and T022).

Tests: **core** = `ai.name_list` (tests/mgl/name_list_check.cpp), **scan** = `ai.plan_artist_scan`, **steps** = the outline check of long plans
(tests/mgl/long_plan_outline_check.cpp), **command** = `cli.studio_song_name_list`, **window** = `test_refused_plan_view`.

| Item | Code | Test |
|---|---|---|
| FR-001 | src/workspace/name_list.cpp `readNameList` | core: usual place, environment, `none`, beside the settings file |
| FR-002 | src/gui/ai_song_flow.cpp:188; src/cli/studio/studio_song.cpp:532 | window `listedNameIsRefusedAndRepaired`; command `refusedByName`: both answers are refused |
| FR-003 | src/orchestration/llm_song_plan.cpp:681 | window: no proposal, line 2; command: line, `retained` holds only the brief |
| FR-004 | src/gui/ai_song_flow.cpp:313, :325; llm_song_plan.cpp:655, :1150 | window: unchanged text stays refused, clean text is accepted |
| FR-005 | name_list.cpp; both callers stop before `begin` | core: folder, too large, locked, UTF-16, Latin-1, missing named file; command `unreadableList`; window `unreadableListStopsQuestionAndRepair` |
| FR-006 | only the number is told; the reason quotes the plan (llm_song_plan.cpp:682) | core: request and reasons; command: song, exports, output; window: its folder and status texts (T023) |
| FR-007 | ai_song_flow.cpp `namesNote`; studio_song.cpp `names_checked` | window: status during the question; command: 3 |
| FR-008 | src/orchestration/plan_artist_scan.cpp `isLetterBeyondAscii` | scan: seven longer words, six neighbours that end a word |
| FR-009 | an absent list is an empty list without a number | command: accepted with 1 call, no `names_checked`; the existing tests run with `none` |
| FR-010 | include/midigenesis/orchestration/long_plan.h `artistDenyList`; src/orchestration/long_plan.cpp:183 | steps: refused with the list, accepted without |
| FR-011 | - | names in tests: Zorblax Quintet, Quib Ferro, Mondrake Vile, Vel |
| SC-001 | FR-003 | window and command |
| SC-002 | FR-005 | command: 0 recorded requests in 3 ways, with a control that counts 1; window: 0 calls |
| SC-003 | FR-006 | core, command and window, each with a control that finds the refused name |
| SC-004 | - | open: needs a run (T021) |
| SC-005 | - | open: needs a run (T022) |
| AC-1 | FR-002, FR-003 | window, command |
| AC-2 | FR-004 | window |
| AC-3 | FR-005 | command, window, core |
| AC-4 | FR-006 | command, core, window |
| US1 scenario 3 | the repair turn uses the same list | command `cleanSecondAnswer` (the window shares the planner; it has no case of its own) |
| US1 scenario 4 | FR-009 | command |

**Not changed on purpose**: `src/orchestration/plan_rule_arms.cpp:104` and `:110` compare prompt rules in experiments. No plan from there is offered
to a person, and the registered runs keep their results, so the list is not used there.
