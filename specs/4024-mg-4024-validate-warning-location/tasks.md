# Tasks: validation warnings say where they are (MG-4024)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 793 to 796 and 870 Passed. "night B4" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 3 (kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/warning-place.md](contracts/warning-place.md)

**Tests**: asked for by the ledger (`mgl.validate.warning_bar_tick_line`).

## Phase 1: Setup

- [x] T001 (night B4: noted in research.md R1 and R7) Confirm on the current commit that no warning has a bar and a tick, for a text plan and a JSON plan, and whether the AI in the studio is given answers of `mgl.validate`; note both in specs/4024-mg-4024-validate-warning-location/research.md

## Phase 2: Foundational

- [x] T002 (gate 32; night B4) Add the optional place to include/midigenesis/mgl/diagnostic.h and to the lint finding in src/mgl/lint.cpp with the fields and rules of data-model.md: "`song_bar`: 1 or more, 0 for a pickup; absent with a `bar_reason`", "`places`: 1 or more when `song_bar` is there", `lane`, `section`, `section_bar`, `bar_reason` one of `whole_song`, `not_played`, `plan_has_errors`, `list_cut`, `line_reason` one of `json_plan`, `list_cut`, and "names: kind `theme` or `harmony`, name, `own_bar`; only when the message counts that one's bars"

## Phase 3: User Story 1 - I jump from a warning to the bar (P1)

**Goal**: bar, tick and line. **Independent test**: the plan of the quickstart.

- [x] T003 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 801 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) [US1] Test `mgl.validate.warning_bar_tick_line` in tests/core_standalone/mg4024_warning_place_check.cpp with the two tables of the plan: a row for each warning code and lint rule that a plan check can give, and a reasoned line for each other one (FR-001, FR-002, FR-004, FR-008, SC-001) [planted: only a JSON path; bar counted in the section; a warning without its token's line; `places` always 1; a theme note that clashes twice says 1; the brief's warning without its line of today; last place first; a new code in neither table; a code that the registry calls an error is given as a warning and stands nowhere]. Severity comes from the finding. One case has two clashes of the same theme note. The four waiting lines of the plan are in from the start; a line without its code isn't red (FR-008)
- [x] T012 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 802 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) [US1] Test `core.mg4024.named_bar_is_the_place` in the same file: every message that names a bar of the song has that bar, and `lint.theme.barline_crossing` and `mgl.harm.cadence_mismatch` have the song bar and name the theme or harmony with its bar (FR-009) [planted: a message on bar 7 gives the start of its track; bar 3 of a theme is given as song bar 3; the harmony isn't named]; hand the tick over at these sites, among them src/mgl/lint.cpp and the cadence check of the harmony
- [x] T004 (gate 32; night B4) [US1] Write src/mgl/warning_place.cpp and call it in src/mgl/editor.cpp for both lists, and in src/cli/mgl_cli.cpp after the `--brief` checks and for lint findings; a place that is there stays
- [x] T005 (gate 32; night B4) [US1] Compare the given bars with the exported song of the example plan in tests/core_standalone/mg4024_warning_place_check.cpp, with a metre change and a pickup (SC-002)

## Phase 4: User Story 2 - Nothing is guessed (P1)

**Goal**: a reason in place of a guess. **Independent test**: title and unused theme.

- [x] T006 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 803 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) [US2] Test `core.mg4024.reason_when_no_place` in tests/core_standalone/mg4024_warning_place_check.cpp for the four bar reasons and the two line reasons, also both together, among them a text plan with more than 100 messages and a brief of another length (FR-003) [planted: a theme that is not played gives bar 1; a JSON plan's title gives one reason; the closing line of a cut text plan gives line 0 and no reason] and finish the reasons in src/mgl/warning_place.cpp

## Phase 5: User Story 3 - Programs read the place (P2)

**Goal**: the same fields everywhere. **Independent test**: command line against MCP.

- [x] T007 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 878 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) [US3] Test `mgl.validate.place_same_in_cli_and_mcp` beside the MCP tests in tests/mcp for plain, `--lint` and `--brief` output and for `mgl.validate`, `mgl.lint` and `mgl.format`, each answer checked against its published schema (FR-001, FR-005) [planted: the MCP tool leaves the place out; the schema of `mgl.lint` lacks it; `--brief` or `--lint --json` lacks it]; then write the fields once and use them in src/cli/mgl_cli.cpp, src/mgl/lint.cpp and src/mcp/tools/mgl_tools.cpp with both schemas
- [x] T008 (independent reader, by reading: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 801 to 804 and 878 Passed. The wording goes in directly by decision 494, rule 3 (owner, 2026-12-31), and is on the owner's list closeout/texts-direct.md; the owner can still object.) [US3] Print the place after the message in src/cli/mgl_cli.cpp with the owner-approved wording; count and update the tests that compare whole printed lines; check that exit codes, order and codes are unchanged (FR-007) [planted: a warning is dropped]

## Phase 6: Polish

- [x] T009 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 804 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Test in tests/core_standalone/mg4024_warning_place_check.cpp that repair texts of the kept plans keep their bytes (FR-006, SC-003) [planted: the place is written into the message]
- [x] T010 (night B4: grammar.md:464-486) [P] Describe the place in docs/mgl/grammar.md
- [x] T011 (gate 32; night B4) Run the targeted tests and the part's user-path test through the real binary

## Dependencies

None on MG-4560 and MG-4569: their lines are in T003 from the start. If their codes are in the program, the first-table line needs its plan; it is the example of case 2 in MG-4569.

T001 → T002 → T003, T012, T004 to T006 → T007, T008 → T009 → T011. T010 at any time after the wording is approved.

**Parallel**: T010 beside T007.

## Implementation strategy

Stories 1 and 2 belong together: a bar without the reasons would guess. Story 3 can follow in a second commit.
