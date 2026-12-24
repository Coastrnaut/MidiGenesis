# Converge: MG-4278

By reading, on 2026-12-23, on branch feat/mg-4262-4278-together at 2befc5ce59, which holds MG-4262, MG-4264, MG-4274 and MG-4278 together. "Met"
means that the code does it and a named test asks for it. Gate 1 (336579c95f, 4,764 of 4,764 passed) has since run the named tests of this feature, all green (ticks in tasks.md); what is still open stands open in tasks.md with its reason. "Open" rows
cannot be decided by reading.

Short names: `window test` = tests/gui/test_engine_swaps_window.cpp; `resume test` = tests/gui/test_composer_resume_run.cpp; `commands` =
tests/cli/engine_swaps_commands.cmake (`cli.engine_swaps_commands`); `case NAME` = a case of tests/core_standalone/engine_callers_check.cpp
(`core.engine_callers.NAME`); `table` = tests/mgl/engine_callers.txt, read by tests/mgl/engine_callers.cmake (`mgl.engine_callers`). Planted faults are
the files planted-4278-NAME.patch, kept outside the repository.

| Item | State | Where it is met | Test [planted fault] |
|---|---|---|---|
| FR-001 only the shared list | met | every place below uses include/midigenesis/generators/engine_swap.h | table |
| FR-002 plan editor | met | src/gui/mgl_editor.cpp:51, from the list kept by src/gui/document.cpp | window test `planEditor` :70 [window-plan-silent] |
| FR-002 workbench: loading, comparison | met | src/gui/composer_workbench.cpp:283, :465 | window test `workbenchLoad` :91, `workbenchComparison` :104 [window-load-silent] |
| FR-002 session: start and resume | met | src/gui/composer_session.cpp:105 (list of the compile over the song's locks), :365 (start), :1195 (resume), :545 (notice), :1413 (panel) | window test `sessionStart` :122; resume test, rows "another engine" and "another engine, locked track" (the lead is locked, the bass is swapped) :203-204 [window-session-silent] |
| FR-003 a staged change carries its swaps | met | src/orchestration/state.cpp:569 and following; composer_session.cpp:877 | window test `sessionProposal` :141; case `staged_change` :215 [window-proposal-silent] |
| FR-004 the words, at most three | met | `engineSwapNotice` in src/generators/engine_swap.cpp | case `texts` :75 [window-many] |
| FR-005 list and number | met | src/cli/studio/studio_plan.cpp:350, :418; src/cli/studio/studio_song.cpp:864-868; src/cli/studio/studio_song_attempts.cpp:39; src/cli/studio/studio_album_export.cpp:591, :660, :767; src/cli_ws/ws_cli.cpp:2157; src/cli/mgl_cli.cpp:810, :1017; src/orchestration/fix_preview.cpp:361; src/mgl/contrast.cpp:155; src/mgl/direction_effects.cpp:455 | commands :105-170, :211-272 [plan-apply-silent, contrast-silent] |
| FR-006 experiments: list only | met | src/cli/studio/studio_lab.cpp:207, :258, :487, :542, :576, :611; src/cli/studio/studio_lab_seam_table.cpp:85; src/cli/studio/studio_analyze_seeds.cpp:58; src/cli/studio/studio_critique_consistency.cpp:70; src/orchestration/critique_iteration.cpp:609; src/orchestration/revision_arms.cpp:164; src/composer/album_bible_arm.cpp:39 | commands :172-209; case `experiments` :316 [lab-number, arm-names-all-parts] |
| FR-007 lines of text | met | src/cli/main.cpp:1490 (batch), :1558 (reproduce); src/qt/library.cpp:221 (set of songs); ws_cli.cpp:2186; contrast.cpp:119; direction_effects.cpp:377; fix_preview.cpp:313; src/orchestration/register_fix.cpp:56 | commands :211-287; case `register_fix` :165; tests/qt/test_mg2321_batch_take_origin.cpp (`backlog.r8_048.ac01`) [register-fix-silent] |
| FR-008 `generate` | met | main.cpp:918 | commands :288; `silent` in this line: case `texts` only [generate-asked-only] |
| FR-009 a model's draft | met | src/orchestration/song_tools.cpp:542, :583, :624, :638 | cases `draft` :258, `draft_without_notes` :282 [draft-reason-told] |
| FR-010 the table of callers | met | tests/mgl/engine_callers.txt, 82 files; the rows of MG-4262 say `tells`, src/orchestration/session_locks.cpp is `told by` the session | table. A count of the same rule by a second script on this branch found 82 files and no difference |
| FR-011 the same bytes without a swap | **open** | texts and lists are left out when there is no swap | `expect_none`, `expect_quiet` in commands, the plain rows of the window and resume tests; the comparison of whole answers is T032 |
| FR-012 notes and stored records as before | **open** | no code that makes notes was changed; the compile over the song's locks is the one of the candidate before | T032 |
| FR-013 nothing new sent, no new consent or right | met | only the answer to a model's own check or proposal, song_tools.cpp:542-638 | case `draft_without_notes`; `ai.untrusted_text_boundary` |
| FR-014 core free of window and network | met | no Qt and no network include in the changed core files | the core guard at configure time; `governance.qt_free_core` |
| FR-015 "asked engine" | met | src/mcp/tools/inspection_tools.cpp:529; src/mcp/tools/arrangement_tools.cpp:413; src/mgl/engine_coverage.cpp:109; include/midigenesis/core/engine_record.h:2; include/midigenesis/mgl/engine_coverage.h | the list of tools, after it is renewed (T031) |
| FR-016 the same list from command and tool | met | as FR-001 | case `same_list` :143 |
| FR-017 later calls of a flow | met | studio_song.cpp:332 (`copySwaps`), :864-868, :942 | commands :135-170 [song-resume-silent] |
| FR-018 the stored summary stays | met | state.cpp keeps the list beside the summary | case `staged_change`; window test `sessionProposal` |
| FR-019 the public page | met | docs/guides/engines.md, "Engine limits" | read; `docs.*` |
| SC-001 a swap found at every place | met; green run open | as FR-002 to FR-009 | the tests above. The program of before gives 71 failures in commands (red log of 2026-12-23) |
| SC-002 every caller in the table | met | as FR-010 | table |
| SC-003 equal answers without a swap | **open** | as FR-011 | T032 |
| SC-004 no stored hash changes | **open** | as FR-012 | T032 |
| SC-005 nowhere the asked engine as the one that played | met | as FR-015 | read |
| US1/AC1 to US1/AC4 | met | as FR-002, FR-003 | window test; resume test |
| US1/AC5 | met | library.cpp:221 | `backlog.r8_048.ac01`; no window calls it so far (FR-007) |
| US1/AC6 | **open** | as FR-011 | the plain rows; T032 |
| US2/AC1 to US2/AC5 | met | as FR-005 to FR-008 | commands |
| US2/AC6 | **open** | as FR-011 | commands; T032 |
| US3/AC1, US3/AC2 | met | as FR-009 | cases `draft`, `draft_without_notes` |
| US4/AC1 to US4/AC3 | met | as FR-010 | table; its four planted faults were red and one harmless change green before the merge; again on this branch: T039 |
| US5/AC1, US5/AC2 | met | as FR-015, FR-019 | read |
| Edge cases: many swaps, preview then apply, refused, attempts, an older notice | met | engine_swap.cpp; studio_plan.cpp:350, :418; studio_song_attempts.cpp:39; composer_session.cpp:545 | case `texts`; commands; window test `planEditor` |
| Edge case: a session looked at, or resumed | met | composer_session.cpp:545 is reached only by a start or a resume | resume test |
| Ledger AC-1 | met | FR-002 to FR-009 | as above |
| Ledger AC-2 | met | FR-010 | table |
| Ledger AC-3 | **open** | FR-011 | T032. The ledger's text does not name the exceptions `engine_swap_count` and `engine_swaps_by_seed` |

## Gaps

- No build, no test, no planted fault was run on this branch (T029, T030, T039).
- The table cannot see a notice that is lost in a file that tells in another place too. For the session only `sessionStart` and the resume test
  would notice it.
- The generated command pages and the list of tools are renewed in the first build (T031, T037).
