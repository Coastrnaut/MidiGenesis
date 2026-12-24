# Specification Quality Checklist: The tool loop's turn limit holds in every order of arrival (MG-4433)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Names in the spec are record fields, codes and test names (spec.md:101-133), allowed by the project rule; no class or function names.
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:63-64 says why it matters: a call the experiment did not allow enters the record.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:16-24 explains the two channels in plain words.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Scenarios, edge cases, requirements, success criteria and assumptions are all filled (spec.md:55-161).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-003 "never run, in any order" against FR-001's plain count when a tool use never reaches the bridge; FR-001 now: the count is what the bridge saw (lead 2026-12-23). The code that takes such a tool use out of the count is not there yet (cli_tool_loop.cpp:275, :372-378; a2eed422132547667 repairs it): open until then. Code repair now in integ/gate-2 (08cfced73b), right by reading; the box stays open for the second look of the text repair. -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 to FR-008 have one meaning each now, and FR-003 fits FR-001. The old count rule left in the clarification is held against CHK011.
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:145-148: equal counts in 100% of runs, planted fault red, existing tests unchanged.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:145-148 speaks of counts and records; `calls_held` is a record name.
- [x] All acceptance scenarios are defined -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): the wall-clock end of a held call (FR-004) had no scenario; US1 scenario 4 added, with "the loop is not started again by itself" (lead); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1-4 (spec.md:80-81) gives the end by the wall clock with stop, code and no second start.
- [x] Edge cases are identified -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): a tool use Claude Code answers itself was missing; edge case added. The code that takes such a tool use out of the count is not there yet (cli_tool_loop.cpp:275, :372-378; a2eed422132547667 repairs it): open until then. Code repair now in integ/gate-2 (08cfced73b), right by reading; the box stays open for the second look of the text repair. -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): spec.md:104-114: never shown, refused, several per turn, tool list, final turn, program ends, own answer of Claude Code.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:157 (only mg_real_run's lanes), 41-42 (not with --max-turns), 107-108 (not the final turn).
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:150-161.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-004's wall-clock half had no scenario or criterion; scenario 4 added; tasks.md:31 plans no test for it yet; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-004: US1-4; FR-001/002/003: US1 1-3 and SC-001; FR-005: US2-2; FR-006/007: SC-001, SC-002; FR-008: SC-001. No test of US1-4 is planned (tasks.md:31): a point for the run, not for the text.
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:57-95: the bad order and the unchanged order.
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): after gate 2; test_cli_tool_loop passed in 5.02 s in gate 1 (log line 1434) but the new row alone needs about 30 s (plan.md:33-34), so it ran without it. The code that takes such a tool use out of the count is not there yet (cli_tool_loop.cpp:275, :372-378; a2eed422132547667 repairs it): open until then.
- [x] No implementation details leak into specification -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Only record names, codes and test names (spec.md:115-133).
- [x] Which public page names this behaviour, and does it change with this feature? (spec Assumptions: none of the guides -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:158-161; no page in docs/cli, docs/guides or docs/mcp names it.
  names how the runner keeps the turn limit; specs/4116 stays as it is)

## Notes

- The author's own review found every item met; the boxes stay open for the outside reader (standing rule: the author
  never ticks a checklist). Product-facing names in the spec (`enforced_by_parent`, `tool.loop_limit`, `cli.timeout`,
  `limit_reached`, the test name `test_cli_tool_loop`, mg_real_run) are names of records and tests, not implementation
  details.
