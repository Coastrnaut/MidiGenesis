# Tasks: continued song joined when only one reading reads as a song (MG-4182)

**Input**: specs/4182-mg-4182-continued-song-one-reading/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)

**Tests**: requested (tests first, made-up charts only).

## Phase 1: Setup

- [x] T001 Take the damage check tests/core_standalone/factory_seam_damage_check.cpp from wip/mg-4182-damage (88298abe47, agent acd7d6cb6add149d6) and register core.factory_seam_damage in tests/core/CMakeLists.txt after core.factory_config_dir

## Phase 2: Foundational

- [x] T002 Declare in include/midigenesis/ai/factory.h: Seam fields `reading`, `reason`, `before`, `after`; `std::optional<std::string> chartMidi(std::string_view text, std::string_view dialect)`; `Join joinContinued(const std::vector<StreamReply>& replies, std::string_view dialect = {})`

## Phase 3: User Story 1 - one possible reading is taken by itself (P1)

**Independent test**: core.factory_run cases with made-up charts.

- [x] T003 [US1] Tests in tests/core_standalone/factory_run_check.cpp ("MG-4182" block): only as sent exports -> taken as_sent with reason, 60 characters on each side; a lost line break -> taken with_break; both give the same MIDI -> as sent; both export with different MIDI -> held naming both [planted: the first reading taken when both are clean and differ]; neither -> held; dialect unknown -> held as today; a number cut in two -> taken and marked "number at the seam"; three pieces, two seams inside a line -> each decided; a grid of 4 bars then BAR 4 at the seam -> taken; a grid of 4 bars then BAR 7 at the seam in a pattern of 8 bars -> held; a w486-shaped comment that would swallow a PAT header when glued -> with_break; in a runner case the raw replies and stream.jsonl stay and nothing is sent again (FR-008)
- [x] T004 [US1] chartMidi in src/ai/factory/factory_join.cpp: text from its "SONG " line to the first "\n```"; chart::compileChart with credit "MG Chart"; nullopt for another dialect, any reader Error, a fatal reading or empty MIDI; mixed: funk, then industrial
- [x] T005 [US1] In joinContinued (src/ai/factory/factory_join.cpp): at a seam inside a line build as_sent and with_break (left text without trailing spaces and tabs, "\n", right text) over the whole text (earlier seams as decided, later pieces as sent); clean = chartMidi + bar rule + FR-028 + FR-029; decide per FR-003; mark "number at the seam"; final whole-text check (FR-005); rule "one_reading"
- [x] T006 [US1] barProblem in src/ai/factory/factory_join.cpp: a pattern's drum grid lines cover bars 1..k (k = '|' groups + 1); BAR lines inside 1..k are no gap; repeats and steps back among BAR lines and a gap beyond the grid are still found (lead 2026-12-22)
- [x] T007 [US1] src/ai/factory/factory_run.cpp: pass opt.dialect to joinContinued; write the seam fields reading, reason, before, after into record.json `joined.seams[]`

## Phase 4: User Story 2 - the group is visible (P2)

- [x] T008 [US2] Test in tests/core_standalone/factory_run_check.cpp: `factory status` counts `joined_inside_line` 1 for a run with one such song
- [x] T009 [US2] src/ai/factory/factory_run.cpp runStatus: count `joined_inside_line` from the last attempt's record; src/ai/factory/factory_cells.cpp: the post warning names the seam, the reading and its reason

## Phase 5: Polish

- [x] T010 [P] docs/cli/README.md: the rule in plain words (two readings, the export decides, held otherwise, status group)
- [x] T011 [P] specs/3912-mg-3912-factory-reply-truncated/amendments/001.md: FR-013 names MG-4182 (a seam inside a line is decided by MG-4182 where only one reading reads as a song)
- [x] T012 Build mg_core_tests through the build token and run core.factory_run, core.factory_seam_damage, core.factory_interleave, cli.factory_cli_route (logs in C:/GIT/MidiGenesis-tmp/mg4182-logs)
- [x] T013 Planted fault (the first reading taken when both are clean and differ) caught by the T003 line; source reverted
- [x] T014 Replay of 2026-12-22's 87 continued songs through joinContinued(replies, "funk") with a throwaway program outside the repo; counts to C:/GIT/MidiGenesis-tmp/drop-replay/; damage rates to the lead (above about 10 per cent: tell research before it goes live)

## Dependencies

T001, T002 -> T003 -> T004..T007 -> T008, T009 -> T010..T014. T010 and T011 run beside the code.

## Implementation Strategy

MVP is US1 (T001-T007). US2 adds the status group.
