# Tasks: The check against the brief reads whole words, like the rest of the program (MG-4254)

**Input**: specs/4254-mg-4254-adherence-reads-whole-words (spec.md, plan.md, research.md, data-model.md, contracts/brief-reading.md, quickstart.md)
**Tests**: required (CLAUDE.md: a user-way test for each AC with its planted fault). Tests first, red on the base.
**Builds**: none until the lead's go; then one shared build of midigenesis, mg_core_tests and the studio (-j 5,
through the build token), then the targeted run of quickstart.md step 5. Every box stays open for the lead.

## Phase 1: Setup

- [x] T001 (2026-12-30: the ledger names this folder in spec_path) Bind the id: the lead runs `mg_ledger bind MG-4254` after the gate (not this agent); spec folder specs/4254-mg-4254-adherence-reads-whole-words
- [x] T002 [P] Made-up fixtures in tests/fixtures/adherence_reading/: a short made-up song (song.mgchart or .mid built in the test), stored.json `{"prompt": "jazz in C sharp minor"}`, marked.json with `"reading": 3`, marked2.json with `"reading": 2`, bad-one.json (`"reading": 1`), bad-four.json (4), bad-text.json ("3"), bad-half.json (2.5), plain.json (both readings the same: "jazz at 90 bpm in F# major, with guitar"), noprompt.json (tempo and key only, with `"reading": 3`)

## Phase 2: Foundational (tests first, red on the base)

- [x] T003 Core check tests/core_standalone/adherence_reading_check.cpp, modes `reading` (US1: the 10-row table of SC-002 through adherenceBriefFromJson with the newest mark equals ai::compileNewPrompt's instruments, mood, creativity and complexity; "jazz in C sharp minor" asks for no arpeggio), `stored` (US2: each row unmarked equals ai::compilePrompt(text) reading 1 item for item, score and asks; the note present exactly where ai::earlierReadingDifferences is not empty and names `"arp" counts inside "sharp"`; marks 1, 4, "3", 2.5 refused with adherence.brief.value; a brief without a prompt has no reading), `report` (US3: every report with a prompt object has `reading`; brief_reading in studio adherence targets with a prompt only), `planted` (earliest reading for typed texts; newest for unmarked briefs; the reading left out of the report; the note written when the readings agree) — every planted fault must be caught
- [x] T004 Register core.adherence_reading_{reading,stored,report,planted} in tests/core/CMakeLists.txt with PASS_REGULAR_EXPRESSION "adherence_reading_check <mode>: OK"
- [x] T005 CLI driver tests/cli/adherence_reading.cmake (cmake_minimum_required 3.25): `adherence SONG --prompt "jazz in C sharp minor"` (no arpeggio item, "reading": 3), `--prompt "A thorny, pleading song about a crusade"` (no horn, lead or mood), `--brief stored.json` (arpeggio as before, "reading": 1, reading_note), `--brief marked.json` (no arpeggio, no note), the four bad marks (exit 5, adherence.brief.value, nothing on standard output), `--brief noprompt.json` (no reading); PLANT mode reads the expectations against the earliest reading's twin texts and every expectation must miss
- [x] T005b [P] Studio way (US1 scenario 4): tests/gui/test_failure_class_card.cpp gains a case with the description "jazz in C sharp minor": the card lists no unmet arpeggio part and equals what `adherence --prompt` marks unmet (stand-in song, QT_QPA_PLATFORM=offscreen); registered beside backlog.cap_0247.ac04 in tests/qt/CMakeLists.txt
- [x] T006 (2026-12-30: both tests, governance.r6_test_honesty and the rows are on main; the three tests Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log) Register cli.adherence_reading and cli.adherence_reading_planted in tests/cli/CMakeLists.txt; honesty entry "adherence-reading-mg4254" in tests/r6/end_user_paths/honesty-reasons.json; sorted rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: User Story 1 - a typed text is checked the way the plan reads it (P1)

**Goal**: FR-003. **Independent test**: T005 `--prompt` cases, T003 `reading`.

- [x] T007 [US1] include/midigenesis/analysis/brief_adherence.h: AdherenceBrief gains `ai::RequestReading reading = Earlier` and `bool readingMarked = false`; document the `reading` field in the brief field comment
- [x] T008 [US1] src/analysis/adherence/brief_parse.cpp: accept `reading` in the known fields; "a whole number from 2 to the newest (3)", else `adherence.brief.value` "field 'reading' must be a whole number from 2 to 3; this version does not know how to read the brief otherwise"; compile the prompt with `ai::compilePrompt(p, Current, Current, reading)`
- [x] T009 [US1] src/cli/adherence_cli.cpp (`--prompt`) and src/shell/adherence_card.cpp: the brief object they build carries `"reading": ai::kNewestRequestReading`

## Phase 4: User Story 2 - a stored brief keeps its reading (P1)

**Goal**: FR-002, FR-005, FR-006, FR-007. **Independent test**: T005 `--brief` cases, T003 `stored`.

- [x] T010 [US2] src/analysis/adherence/brief_parse.cpp briefAdherenceJson: the prompt object gains `reading`; for an unmarked brief with ai::earlierReadingDifferences(prompt) not empty, `reading_note` in contract §4's words; nothing else changes
- [x] T011 [US2] src/analysis/adherence/adherence_instrument.cpp: AdherenceTargets carries the reading of a prompt brief; the report writes `brief_reading` after `brief_source` only then (contract §5)

## Phase 5: User Story 3 - the report names the reading (P2)

**Goal**: FR-004, FR-008. **Independent test**: T003 `report`.

- [x] T012 [US3] src/mcp/tools/evaluation_tools.cpp: the brief schema lists `reading` (integer 2..3, "how the prompt is read: 3 the newest; absent = 1, as a stored brief")
- [x] T013 [P] [US3] docs/cli/README.md adherence section: the mark, the typed-text rule, `reading` and `reading_note`; regenerate the interface index (tests/governance/interface_index/interface_index.cmake MODE=write) after the build

## Phase 6: Polish

- [x] T014 (2026-12-30, from the log: gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: the adherence tests, test_failure_class_card, governance.interface_index and governance.r6_test_honesty Passed) After the lead's go: one build, then the targeted run (quickstart.md step 5 plus `^cli\.adherence_unmeasured$`, tests/scripts adherence_cli_check, gui failure_class_card with QT_QPA_PLATFORM=offscreen and a timeout, `^governance\.(interface_index|r6_test_honesty)$`)
- [x] T015 Converge (speckit-converge) and report every new test name to the lead

## Dependencies

T002 → T003..T006 (red) → T007 → T008 → T009..T012 → T013 → T014 → T015. US2 and US3 need T007-T008; T012 and T013 can go beside T010-T011.

## Parallel examples

- T002 beside T003 (different files); T012 beside T010; T013 docs beside T011.

## Implementation strategy

MVP: US1 (T007-T009) with the US2 default (reading 1 for unmarked briefs), which T008 gives for free; then the report fields (T010-T012).

## Phase 7: Convergence

- [x] T016 Add an MCP case to tests/core_standalone/adherence_reading_check.cpp (mode mcp): evaluate.adherence with `{"prompt": "jazz in C sharp minor"}` and no mark names reading 1 and carries reading_note, with a planted fault (the note left out) per US3/AC1 (partial)
- [x] T017 Name the brief field `reading` (2..3, absent = 1) in the `midigenesis adherence` usage text in src/cli/adherence_cli.cpp:27, as docs/cli/README.md does, per FR-008 (partial)
- [x] T018 Ask the lead for a wording note (or amendment) on FR-001 and SC-005: through MCP a mark outside 2..3 is refused by the listed schema bound with mcp.tool.invalid_arguments before the brief reader's adherence.brief.value (tests/core_standalone/adherence_reading_check.cpp mode mcp) per FR-001 (partial)

Ticks 2026-12-25 (slot-2, HEAD 9ed49b2582 after the integ/rolling merge 8cc4e5cc87): ticked from the targeted run C:/GIT/MidiGenesis-tmp/g20/green1.log (146 tests, 144 passed; the two failures, governance.r6_test_honesty and test_layered_roll_interact, are outside these tasks and fixed in the next commit), the ledger's spec_path for the bind, and the generated files that already list the feature.

T014 ticked 2026-12-25 from C:/GIT/MidiGenesis-tmp/g20/green1.log (core/cli/mcp/gui adherence tests, test_failure_class_card, governance.interface_index passed) and green2.log (governance.r6_test_honesty passed after the cli.screen_export_detail reason and the mg_mgid_test build). cli.adherence_unmeasured has the real name cli.adherence.unmeasured_listed (passed).

Note 2026-12-30: the ticks and the second converge come from 9ed49b2582, e27cb40465 and ab5b9f7b43, which had not reached main. The adherence tests named there also Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log.
