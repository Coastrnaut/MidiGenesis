# Specification Quality Checklist: Recovery counts a record without its line break (MG-4202)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs)
- [ ] Focused on user value and business needs
- [ ] Written for non-technical stakeholders
- [ ] All mandatory sections completed

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain
- [ ] Requirements are testable and unambiguous
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-006's first half had no criterion though test_project.cpp:141-150 compares the bytes; SC-002 now says an autosave writes the same bytes; open for a second look
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-001..003 proven (test_project, test_ws_cli, test_recovery_journal_kept passed in gate 1); SC-004 (old rule put back) only as a note in tasks.md:40-41, no log
- [ ] No implementation details leak into specification

## Notes

- The boxes stay open. A reader who did not write the specification judges them.
