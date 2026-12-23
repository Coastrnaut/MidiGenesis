# Converge: MG-4274

By reading, on 2026-12-23, on branch feat/mg-4262-4278-together at 7bd3c24eca. **Nothing here was built or run.** "Met" means that the code does it and
a named test asks for it; the first green run is still owed for every row. "Open" rows cannot be decided by reading.

Short names: `case NAME` = a case of tests/core_standalone/engine_that_played_check.cpp (`core.engine_that_played.NAME`); `auto script` =
tests/cli/auto_engine_swaps.cmake (`cli.auto_engine_swaps`). Planted faults are the files planted-4274-NAME.patch, kept outside the repository.

| Item | State | Where it is met | Test [planted fault] |
|---|---|---|---|
| FR-001 one shared list | met | include/midigenesis/generators/engine_swap.h; src/generators/engine_swap.cpp (`addEngineSwaps`, `addEngineSwapList`, `engineSwaps` of a song report); src/mgl/compiler.cpp:538 (of a compile) | case `list` :109 |
| FR-002 what an entry says | met | engine_swap.cpp:54-76; a silent section has no `played` | cases `list`, `tools_silent` :353 [wrong-name] |
| FR-002 a locked part is no swap | met | compiler.cpp:1248-1253: warning, list and count are taken back when the locked track of the song below is kept | case `locked_track` :236: compile, loaded plan and composition state; whole track, other track, one note [locked-track-named] |
| FR-003 the tools | met | src/mcp/tools/workspace_tools.cpp:154, :178, :240, :278, :290; edit_tools.cpp:147, :175; generator_tools.cpp:424, :489; rhythm_tools.cpp:501; authoring_tools.cpp:167, :206; song_workspace_tools.cpp:268; evolution_tools.cpp:594, :649 | cases `tools_song` :279, `tools_project` :307, `tools_silent` :353, `compose_draft` :413, `search_tool` :502 [edit-silent, draft-silent] |
| FR-004 only what the edit wrote; a draft after its rounds | met | src/mgl/transaction.cpp:364; src/orchestration/full_song_workflow.cpp:765-770; src/orchestration/durable_critique.cpp:154 and following | cases `tools_project`, `draft_review` :452, `list` [whole-song, draft-old-list, draft-not-written]. A round that changes a swap, through the tool: T038, **open** |
| FR-005 best of n | met | src/cli/studio/studio_auto.cpp:451 (each version), :479 (the winner, from the run of its seed) | auto script, `narrow` and `one` [winner-silent] |
| FR-006 the search | met | evolution_tools.cpp:594 (each part of a version), :649 (kept version) | case `search_tool` |
| FR-007 batch, crossing, change, campaign | met | src/evolution/evolution.cpp; src/evolution/campaign.cpp:189 | case `evolution` :566 [first-parent]. A change inside a whole evolution: T023, **open** |
| FR-008 benchmark and lab arm | met | src/evolution/comparative_benchmark.cpp:869; src/evolution/lab_commands.cpp:267 | case `benchmark` :656 |
| FR-009 the generator's report | met | src/generators/song.cpp:1086, :1165-1167 | case `song_report` :167 [report-asked] |
| FR-010 the same bytes without a swap | **open** | the list is left out when it is empty (engine_swap.cpp:55) | cases `tools_plain` :365, `song_report`, `one_section` show that the list is absent and the hashes are those of before; the comparison of whole answers is T022 |
| FR-011 notes and order as before | **open** | no code that makes or ranks notes was changed; a locked track keeps the notes it kept before | case `one_section` :194 and auto script, `one` and `none`, hold the hashes of the program of before; the comparison of the MIDI bytes is T019 |
| FR-012 stored songs and records stay | met | song.cpp:993, :1334: the saved text keeps the asked engine | cases `song_report` :183, `one_section` |
| FR-013 core free of window and network | met | no Qt and no network include in the changed core files | the core guard at configure time; `governance.qt_free_core` |
| FR-014 the number, also 0, only after a look | met | engine_swap.cpp:49-52; tool_support.h:265; studio_auto.cpp:478-481 (only best of n) | cases `tools_plain`, `search_tool`; auto script, `wide` and `other` [no-zero, zero-without-look] |
| FR-015 no number in pinned results | met | campaign.cpp:189, src/evolution/staged_campaign.cpp:229, comparative_benchmark.cpp:869, lab_commands.cpp:267 use the list alone | cases `evolution`, `benchmark` [number-in-campaign] |
| FR-016 the same on every route | met | every route reads `mgl::engineSwaps` or the song report through the one conversion; the locked track is taken back in the compiler itself, so it holds for all of them | case `one_section`; case `locked_track` |
| FR-017 the public page | met | docs/guides/engines.md, "Engine limits" | read; `docs.*` |
| SC-001 a swap found at every place | met; green run open | as FR-003, FR-005 to FR-009 | the cases above |
| SC-002 equal to before without the number | **open** | as FR-010 | T022; no pinned hash was changed on this branch |
| SC-003 a comparison in which all are swapped | met | as FR-005, FR-006 | auto script `narrow`: three of three versions; case `search_tool` |
| SC-004 notes and hash of a swapped song as before | **open** | as FR-011 | T019 |
| SC-005 no 0 without a look | met | as FR-014 | auto script `other`; `cli.album_names_real_songs`, `studio auto run` [zero-without-look]. A refused edit in the search: T032, **open** |
| US1/AC1, US1/AC2, US1/AC3 | met | as FR-003, FR-004 | cases `tools_song`, `tools_project`, `tools_silent` |
| US1/AC4 | **open** | as FR-010 | case `tools_plain`; T022 |
| US1/AC5 | met; green run open | as FR-016 | case `one_section`; auto script `one`, `none` |
| US1/AC6 | met; green run open | song_workspace_tools.cpp:268 | case `compose_draft` |
| US2/AC1, US2/AC2, US2/AC3 | met | as FR-005 to FR-007 | auto script; cases `search_tool`, `evolution` |
| US2/AC4 | **open** | as FR-010, FR-011 | auto script `wide`; T022 |
| US3/AC1, US3/AC2 | met | song.cpp:1165-1167 | case `song_report` |
| US3/AC3 | **open** | as FR-010 | case `song_report`; T022 |
| Edge cases: some sections, same names, a few bars, refused, more than 200, a repeated swap | met | engine_swap.cpp (`writeOverEngineSwaps`), transaction.cpp:364, tool_support.h:265 | cases `list`, `tools_project`, `one_section`, `search_tool` |
| Edge case: a locked part, or only locked notes | met | compiler.cpp:1248-1253 | case `locked_track` |
| Ledger AC-1 | met | FR-003 | [edit-silent] |
| Ledger AC-2 | met | FR-005, FR-006 | [winner-silent, wrong-name] |
| Ledger AC-3 | met | FR-009 | [report-asked] |
| Ledger AC-4 | **open** | FR-010, FR-012 | T022. The ledger's text does not name the exception `engine_swap_count` |

## The locked track and pinned results

A track can only be locked in a song that lies below the plan. The pinned results of FR-015, the reproduction of a package and the registered
experiments compile a plan without a song below it, so the repair of T039 changes no pinned output and no registered record. This was read, not run.

## Gaps

- No build, no test, no planted fault was run on this branch (T019, T022, T031, T037, T039, T040).
- Open by their own words: T022, T023, T032, T038.
- The fixture tests/fixtures/mcp/interop/tools.catalog.txt is older than the new descriptions and is renewed in the first build (T020).
- The ledger row names a folder that does not exist (`specs/4274-mg-4274-results-name-the-engine-that-played`).
