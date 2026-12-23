# MG-4260, MG-3939, MG-4207: where the work stands

Written 2026-12-23 by the agent that built it, for the one who goes on. Commit ids are of that day.

## Branch and state

- Branch `feat/mg-4260-3939-one-answer-rule`, worktree `C:/GIT/MidiGenesis/.claude/worktrees/agent-rploop`.
- **Built and tested: `5c8867df96`**, 53 of 53, tree clean. Logs in `C:/GIT/MidiGenesis-tmp/spec6-logs/one-answer/`: `full53.ctest.log`, `full53-cases.log` (cases of three programs). `core.api_verb_route` is not among the 53; it ran only with a planted fault.
- **Written after it and never compiled**: the repairs below, commits `0554f997a3` to `07bfdb40bc`.
- **The build folder holds the planted build.** It behaves normally while `MG_PLANT` is unset, but build again before you trust a result.
- `git add` your own files only. No checklist box and no task is ticked without a log.

## Repairs after the second reading (`C:/GIT/MidiGenesis-tmp/rechecks/round3-read-r.md`), not built

| Point | Commit | Rule | Test |
|---|---|---|---|
| a running request can't be taken away | `0554f997a3` | FR-030 | `anotherRequestLeavesTheRunningOne`, `createOnTheFirstPageLeavesTheRunningRequest` |
| brief part: an answer whose song is gone counts as unsaved | `05f94ecd43` | FR-031 | `briefAnswerWhoseSongIsGone` |
| changed settings let the running request finish | `df5ce9d649` | FR-032 | `changedSettingsLeaveTheRunningRequest` |
| the part of a broken stream | `9526eaed1a` | FR-033 | `test_stream`, `test_streaming_claude`, `partOfABrokenStreamIsShown`, session record check |
| MG-4207: a newer row stays unlinked | `07bfdb40bc` | MG-4207 T040 | `approvalLinksTheAcceptedScore` |

Next: build, then these tests, the 53 and `core.api_verb_route`; add `test_stream`, `test_streaming_claude`, the audit and provider tests, and the tests of MG-4071, MG-4105 and MG-4106. Then the third table of quickstart.md, and fault 1 of MG-3939's quickstart.md, which was planted only in the old code.
MG-3939's new evidence is in its `evidence/` folder.

## Commands (Git Bash, from the worktree)

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DMAX_WAIT=7200 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target <targets> -- -k 0`

Test: `QT_QPA_PLATFORM=offscreen cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DMAX_WAIT=7200 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "<regex>" -j 8 --timeout 900 --output-on-failure`

- Regex of the 53: `tools/r1.txt` in the log folder, plus `|^governance\.(interface_index|r6_test_honesty)$`.
- Targets of the 53: mg_core_tests mg_qt_tests mg_studio_tests mg_evidence mg_evidence_poll mg_evidence_standin_cli mg_repo_check midigenesis midigenesis_ws midigenesis_ws_mcp midigenesis_studio midigenesis_studio_core mg_budget_journal_check mg_oracle_rp218_fixtures mg_oracle_smf mg_oracle_stats mg_oracle_tempo_map mg_mgid_test mg_oracle_visual mg_ne6_test mg_ledger. A missing one looks like a red test.
- `tools/` in the log folder holds the helpers: `b.sh`, `t.sh`, `pl.sh`, `ed.py`. The worktree path is written inside them.

## Planted faults

One switched build, one run per fault with `MG_PLANT=<id>`. Never commit it. To plant again: `python tools/plant1.py <full path of tools>` in the worktree, build, `pl.sh <folder> <id>=<regex>`, then `git checkout -- src`. The patch as it ran: `planted.patch`. One log per fault: `planted/<id>.log`.

All 33 were caught at `5c8867df96`:

- a1 to a9, a11 to a14: the first table of quickstart.md, in its order (a10 is the second writer below).
- b1 to b7: its second table.
- c2, c3, c4, c7, c8, c11, c14, c26, c27, c28, c33, c34, c35: MG-4207; the number is that of the task.
- c27 was noticed by the core check only; `test_mg4207_session_record` passed with it.

Shown another way: the crash at shutdown (`t7red.ctest.log`, before the repair) and a second writer (inside `oneAnswerGivesOneRowAndOneTranscript`).
Never planted: MG-4207 T006 (held connection), T009 (read-only writes), T012, T013; everything in the third table of quickstart.md; a provider's change that links the newest row (MG-4207 T040).

## Tasks still open

- MG-4260: every task and checklist box. The code is there; tick from logs, after the repairs are built and green.
- MG-4207: T024, T025 and T034 to T040.

## Merge with `integ/round3-small`

17 files; file by file in `C:/GIT/MidiGenesis-tmp/rechecks/merge-one-answer.md`.

Also: `cli.chart_filled_row` (MG-4253) has no row in `tests/governance/gate_core_step/core-step-dropped-tests.tsv`; its neighbours have one.

## MG-3986 and MG-4149: text and code only, nothing compiled or run

Worktree `C:/GIT/MidiGenesis/.claude/worktrees/agent-rploop-text` (no build folder). Both contain main c5a5429958.

- **MG-3986**, `feat/mg-3986-plan-edit-key-sections` at `6dd47e2214`. Open: T019 (build, tests, test-audit rows with `test_audit.cmake -DBLESS=ON`, interface index), T020 (faults d1 to d7), T021 and T023 from logs. Regex: `ai\.plan_edit|ai\.brief_key_text|core\.ai_song_flow|plan_editing|plan_editor_panel|test_ai_song_flow|plan_value_choice|r6_studio_song|studio_song`. Conflict with this branch: `tests/gui/test_ai_song_flow.cpp`, a list of test slots; keep all four.
- **MG-4149**, `fix/name-list` at `f0f5f3ca1e`. Open: T021 (build, tests, audit rows, index), T022 (faults e1 to e6), T023. Regex: `^ai\.(name_list|plan_artist_scan)$|cli\.studio_song_(name_list|launch)|refused_plan_view|ai_song_flow|long_plan|consent`. Merges here without a conflict.
- Cheapest way: merge both on top of this branch and build once. `tools/plant2.py` holds d1 to e6; it was only applied as a trial, never compiled.
