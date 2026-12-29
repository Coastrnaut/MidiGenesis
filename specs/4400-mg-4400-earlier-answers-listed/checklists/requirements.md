# Specification Quality Checklist: A later answer that can't be stored doesn't hide the earlier ones (MG-4400)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no class or function
- [x] Focused on user value and business needs -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:34-38 (paid answers seem lost, the person pays again)
- [x] Written for non-technical stakeholders -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): told by what the window says
- [x] All mandatory sections completed -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): all sections are there

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no marker
- [x] Requirements are testable and unambiguous -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-004 did not say that Open approvals opens all the same when only the end can't be recorded (the plant listed-not-opened demands it); added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-004 (spec.md:98-100) now separates the hand-over that fails (US2-3: says so again) from the end that fails (opens all the same and says so); the edge case :73-74 agrees.
- [x] Success criteria are measurable -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): counts
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no tool named
- [x] All acceptance scenarios are defined -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1 3, US2 3 scenarios
- [x] Edge cases are identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:71-86
- [x] Scope is clearly bounded -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions: the lost answer and command-line runs are named as outside
- [x] Dependencies and assumptions identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-4048, 4131, 1456 named (the unnamed change of 4048 was CHK008)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-009 (the guide) had none; SC-005; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-009 has SC-005 (spec.md:122), true at docs/guides/ai-composer.md:194-196; FR-001/005: SC-001; FR-002: SC-002; FR-003: US1-3; FR-004: US2 and SC-003; FR-006/007: edge cases :75-77; FR-008: US1-1.
- [x] User scenarios cover primary flows -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): one storing fails; nothing can be written any more
- [ ] Feature meets measurable outcomes defined in Success Criteria (tick taken back 2026-12-28, coordinator's ruling: the tick below was made by the record builder, not by an independent reader, and its planted-fault runs were on f7e9e85029, before T017's code change in the same dialog files, so SC-004 is not shown for the present code; open until an outside reader confirms every outcome on it) -> undecidable, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): gate 1 passed test_mg4400_earlier_answers_listed and backlog.mg4400.ac01..ac03; SC-004 wants planted-fault runs, no line in work/plants/results.tsv -> now right (record builder, by hand): gate 1 (C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log) passed test_mg4400_earlier_answers_listed and backlog.mg4400.ac01..ac03; all ten plants of quickstart.md are caught on f7e9e85029 (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/plants-table.txt: returns-at-once, silent-window, button-only-opens, approvals-not-shown; plants-table-2.txt: tab-not-updated, lost-answer-unsaid, locked-numbers-unsaid, listed-unsaid, window-listed-unsaid, listed-not-opened); SC-005 is the guide (CHK013)
- [x] No implementation details leak into specification -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): as "No implementation details"

## Notes

- Every box stays open: an independent reader judges them.
