# Converge: MG-4254 (2026-12-23, slot agent-alias, branch feat/mg-4254-adherence-whole-words)

Result: tasks appended (Phase 7: T016-T018); T016 and T017 built at 933ae9dc85, T018 settled by the lead's ruling of
2026-12-23 (spec FR-001, SC-005, User Story 2 scenario 4 and contracts/brief-reading.md section 1 corrected). Logs, in
C:/GIT/MidiGenesis-tmp/agent-alias-scratch/ (outside the repository): test4254.log (first targeted run, 17 of 20; the
three failures are named below), test4254b.log (cli.adherence_reading and _planted after 345e8079ac), test4254c.log
(governance.gate_core_step_dropped_list), test4254d.log and test4254e.log (the MCP tests at eba97feda3) and
test4254f.log (11 of 11 at 933ae9dc85: core.adherence_reading_*, mcp.adherence_reading_schema and _planted,
cli.adherence_reading and _planted, cli.adherence, cli.adherence.unmeasured_listed, governance.interface_index).
Still open: governance.r6_test_honesty with every program built, which runs in the integration build (T006, T014).

Second converge 2026-12-25 (after the group's gap tasks and the integ/rolling merge, HEAD 8cc4e5cc87): converged, no new
task. Every FR, SC and scenario is met in the merged tree; the code lines moved with the merge and are re-read below
(brief_parse.cpp mark :155-162 was :150, report :412-413 was :407-408; evaluation_tools.cpp :1005 was :967). T006's
registrations are in the tree (tests/cli/CMakeLists.txt:2084-2091, tests/core/CMakeLists.txt:3261-3272,
tests/qt/CMakeLists.txt:976, honesty-reasons.json:165, core-step-dropped-tests.tsv:1002-1003 and :1731); its box and T001
and T014 stay with the lead (bind, gate run). No proving test of this feature is new today; governance.r6_test_honesty
with every program built is still to be read from the integration build.

| Item | Code (file:line, HEAD 8cc4e5cc87) | Proving ctest name(s) |
|---|---|---|
| FR-001 the mark 2..3; other values refused | src/analysis/adherence/brief_parse.cpp:148 (known field), :155-162 (2..newest, adherence.brief.value); MCP schema src/mcp/tools/evaluation_tools.cpp:1005 (mcp.tool.invalid_arguments) | core.adherence_reading_stored (refusals), cli.adherence_reading (bad-one, bad-four, bad-text, bad-half), mcp.adherence_reading_schema (mark 4) |
| FR-002 marked brief read with its mark, unmarked with reading 1 | src/analysis/adherence/brief_parse.cpp:155-162, compile :171 | core.adherence_reading_stored, cli.adherence_reading (stored.json, marked.json, marked2.json) |
| FR-003 typed texts read with the newest | src/analysis/adherence/brief_parse.cpp:380-384 (typedBriefJson); src/cli/adherence_cli.cpp:85; src/shell/adherence_card.cpp:19 | core.adherence_reading_reading, cli.adherence_reading (--prompt), gui.adherence_card_whole_words |
| FR-004 reports name the reading; brief_reading | src/analysis/adherence/brief_parse.cpp:412; src/analysis/adherence/adherence_instrument.cpp:313, :384 | core.adherence_reading_report, cli.adherence_reading |
| FR-005 reading_note where the readings differ | src/analysis/adherence/brief_parse.cpp:387-393 (briefReadingNote), :413 | core.adherence_reading_stored, cli.adherence_reading (cmake:83, :94), mcp.adherence_reading_schema (no mark) |
| FR-006 unmarked briefs unchanged | src/analysis/adherence/brief_parse.cpp:155 (absent = 1), :171 | core.adherence_reading_stored (against the reading 1 compile), cli.adherence, backlog.cap_0247.* |
| FR-007 briefs without a prompt name no reading | src/analysis/adherence/brief_parse.cpp:388, :412 (only with a prompt text) | core.adherence_reading_report, cli.adherence_reading (noprompt.json, cmake:102-103) |
| FR-008 schema, help, docs, field list, interface index | evaluation_tools.cpp:1005; adherence_cli.cpp:30-32 (usage); docs/cli/README.md:3405-3411 | mcp.adherence_reading_schema, governance.interface_index |
| FR-009 made-up texts and songs | tests/fixtures/adherence_reading/, composed songs | all of the above |
| SC-001 / AC-1 | as FR-003 | cli.adherence_reading, cli.adherence_reading_planted, core.adherence_reading_planted |
| SC-002 the 10-row table | as FR-003 | core.adherence_reading_reading |
| SC-003 / AC-2 | as FR-002, FR-005, FR-006 | core.adherence_reading_stored, core.adherence_reading_planted |
| SC-004 / AC-3 | as FR-004 | core.adherence_reading_report, core.adherence_reading_planted |
| SC-005 refusals | as FR-001 | core.adherence_reading_stored, cli.adherence_reading, mcp.adherence_reading_schema |
| US1/AS1 `--prompt "jazz in C sharp minor"`: no arpeggio, reading 3 | adherence_cli.cpp:85 -> src/analysis/adherence/brief_parse.cpp:380-384 | cli.adherence_reading, core.adherence_reading_reading |
| US1/AS2 "thorny, pleading ... crusade": no horn, lead or mood | as FR-003 | cli.adherence_reading (cmake:68), core.adherence_reading_reading |
| US1/AS3 text both readings agree on: only the reading is new | as FR-003, FR-006 | core.adherence_reading_reading (kPlain, check.cpp:59), cli.adherence_reading |
| US1/AS4 studio card: no unmet arpeggio | adherence_card.cpp:19 | gui.adherence_card_whole_words |
| US2/AS1 unmarked brief: as before, reading 1, note | src/analysis/adherence/brief_parse.cpp:155, :387-393, :412-413 | core.adherence_reading_stored, cli.adherence_reading (cmake:83) |
| US2/AS2 marked 3: no arpeggio, no note | src/analysis/adherence/brief_parse.cpp:155-162, :388 | core.adherence_reading_stored, cli.adherence_reading (cmake:87) |
| US2/AS3 unmarked, readings agree: no note | src/analysis/adherence/brief_parse.cpp:387-393 | cli.adherence_reading (plain, cmake:94), core.adherence_reading_stored |
| US2/AS4 marks 1, 4, "3", 2.5 refused (CLI adherence.brief.value; MCP mcp.tool.invalid_arguments) | src/analysis/adherence/brief_parse.cpp:155-160; evaluation_tools.cpp:1005 | core.adherence_reading_stored, cli.adherence_reading, mcp.adherence_reading_schema, mcp.adherence_reading_schema_planted |
| US2/AS5 no prompt: no reading, otherwise unchanged | src/analysis/adherence/brief_parse.cpp:388, :412 | core.adherence_reading_report (check.cpp:192-201), cli.adherence_reading (noprompt.json) |
| US3/AS1 MCP with mark 3 names 3; without, reading 1 and the note | evaluation_tools.cpp:1005 -> src/analysis/adherence/brief_parse.cpp:412-413 | mcp.adherence_reading_schema, mcp.adherence_reading_schema_planted |

Failures of the first run (test4254.log), all fixed or outside this feature: cli.adherence_reading and _planted lost the
backslashes of their patterns inside a CMake macro (policy CMP0219 OLD), fixed in 345e8079ac; governance.r6_test_honesty
missed the reasons of three scripts from fix/brief-faults (request_reading.cmake, brief_genre.cmake, plan_length.cmake),
added in 49ec0147b0, and named 82 tests of programs this slot did not build.
