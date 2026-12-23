# Converge: MG-4254 (2026-12-23, slot agent-alias, branch feat/mg-4254-adherence-whole-words)

Result: tasks appended (Phase 7: T016-T018); T016 and T017 built at 933ae9dc85, T018 settled by the lead's ruling of
2026-12-23 (spec FR-001, SC-005, User Story 2 scenario 4 and contracts/brief-reading.md section 1 corrected). Logs, in
C:/GIT/MidiGenesis-tmp/agent-alias-scratch/ (outside the repository): test4254.log (first targeted run, 17 of 20; the
three failures are named below), test4254b.log (cli.adherence_reading and _planted after 345e8079ac), test4254c.log
(governance.gate_core_step_dropped_list), test4254d.log and test4254e.log (the MCP tests at eba97feda3) and
test4254f.log (11 of 11 at 933ae9dc85: core.adherence_reading_*, mcp.adherence_reading_schema and _planted,
cli.adherence_reading and _planted, cli.adherence, cli.adherence.unmeasured_listed, governance.interface_index).
Still open: governance.r6_test_honesty with every program built, which runs in the integration build (T006, T014).

| Item | Met by (code) | Test |
|---|---|---|
| FR-001 the mark 2..3; other values refused | src/analysis/adherence/brief_parse.cpp:143 (known field), :150 (2..newest, adherence.brief.value); MCP schema src/mcp/tools/evaluation_tools.cpp:967 (mcp.tool.invalid_arguments, src/mcp/protocol/schema_validator.cpp:159-169) | core.adherence_reading_stored (refusals), cli.adherence_reading (bad-one, bad-four, bad-text, bad-half), mcp.adherence_reading_schema (mark 4) |
| FR-002 marked brief read with its mark, unmarked with reading 1 | brief_parse.cpp:150 | core.adherence_reading_stored, cli.adherence_reading (stored.json, marked.json, marked2.json) |
| FR-003 typed texts read with the newest | brief_parse.cpp:378 (typedBriefJson); src/cli/adherence_cli.cpp:85; src/shell/adherence_card.cpp:19 | core.adherence_reading_reading, cli.adherence_reading (--prompt), gui.adherence_card_whole_words |
| FR-004 reports name the reading; brief_reading | brief_parse.cpp:407; src/analysis/adherence/adherence_instrument.cpp:312, :383 | core.adherence_reading_report |
| FR-005 reading_note where the readings differ | brief_parse.cpp:386, :408 | core.adherence_reading_stored, cli.adherence_reading, mcp.adherence_reading_schema (no mark) |
| FR-006 unmarked briefs unchanged | brief_parse.cpp:150 (absent = 1) | core.adherence_reading_stored (against the reading 1 compile), cli.adherence, backlog.cap_0247.* |
| FR-007 briefs without a prompt name no reading | brief_parse.cpp:407 (only with a prompt) | core.adherence_reading_report, cli.adherence_reading (noprompt.json) |
| FR-008 schema, help, docs, field list, interface index | evaluation_tools.cpp:967; adherence_cli.cpp:30-31 (usage); docs/cli/README.md:3090-3093 | mcp.adherence_reading_schema, governance.interface_index |
| FR-009 made-up texts and songs | tests/fixtures/adherence_reading/, composed songs | all of the above |
| SC-001 / AC-1 | as FR-003 | cli.adherence_reading, its planted twin, core.adherence_reading_planted |
| SC-002 the 10-row table | as FR-003 | core.adherence_reading_reading |
| SC-003 / AC-2 | as FR-002, FR-005, FR-006 | core.adherence_reading_stored, core.adherence_reading_planted |
| SC-004 / AC-3 | as FR-004 | core.adherence_reading_report, core.adherence_reading_planted |
| SC-005 refusals | as FR-001 | core.adherence_reading_stored, cli.adherence_reading, mcp.adherence_reading_schema |
| US3/AC1 MCP with and without the mark | evaluation_tools.cpp:967 | mcp.adherence_reading_schema, mcp.adherence_reading_schema_planted (4 of 4 planted faults caught) |

Failures of the first run (test4254.log), all fixed or outside this feature: cli.adherence_reading and _planted lost the
backslashes of their patterns inside a CMake macro (policy CMP0219 OLD), fixed in 345e8079ac; governance.r6_test_honesty
missed the reasons of three scripts from fix/brief-faults (request_reading.cmake, brief_genre.cmake, plan_length.cmake),
added in 49ec0147b0, and named 82 tests of programs this slot did not build.
