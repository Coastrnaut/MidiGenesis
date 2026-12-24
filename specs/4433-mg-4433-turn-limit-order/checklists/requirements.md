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
- [ ] Requirements are testable and unambiguous
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:145-148: equal counts in 100% of runs, planted fault red, existing tests unchanged.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:145-148 speaks of counts and records; `calls_held` is a record name.
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:157 (only mg_real_run's lanes), 41-42 (not with --max-turns), 107-108 (not the final turn).
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:150-161.

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:57-95: the bad order and the unchanged order.
- [ ] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Only record names, codes and test names (spec.md:115-133).
- [x] Which public page names this behaviour, and does it change with this feature? (spec Assumptions: none of the guides -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:158-161; no page in docs/cli, docs/guides or docs/mcp names it.
  names how the runner keeps the turn limit; specs/4116 stays as it is)

## Notes

- The author's own review found every item met; the boxes stay open for the outside reader (standing rule: the author
  never ticks a checklist). Product-facing names in the spec (`enforced_by_parent`, `tool.loop_limit`, `cli.timeout`,
  `limit_reached`, the test name `test_cli_tool_loop`, mg_real_run) are names of records and tests, not implementation
  details.
