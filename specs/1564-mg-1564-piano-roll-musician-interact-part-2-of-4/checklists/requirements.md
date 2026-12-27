# Specification Quality Checklist: MG-1564 Initial-axis drag, keyboard reach in dense chords, open a finding in the roll

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs) -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:13 named the internal function selectFinding; now "opening a finding from the list"; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 36): repaired with its sentence (the Why lines of US1 and US3 are the records builder's wording; the reader gave only US2's); open until a reader has seen the repair
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Each story is a thing the musician does and cannot do today: a drag that keeps the pitch (:30-37), every note from the keyboard (:39-46), a finding opened in the roll (:48-58).
- [ ] Written for non-technical stakeholders -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 39): repaired with its sentence (the Why lines of US1 and US3 are the records builder's wording; the reader gave only US2's); open until a reader has seen the repair
- [ ] All mandatory sections completed -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 40): repaired with its sentence (the Why lines of US1 and US3 are the records builder's wording; the reader gave only US2's); open until a reader has seen the repair

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None in spec.md:1-91; five questions are answered.
- [ ] Requirements are testable and unambiguous -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 42): repaired with its sentence (the Why lines of US1 and US3 are the records builder's wording; the reader gave only US2's); open until a reader has seen the repair
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): SC-001: 3 tests and 3 planted faults; SC-002: named tests pass, with the two allowed changes named (:85-86).
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Test names only, which CLAUDE.md allows as product-facing; no function or class in :85-86.
- [x] All acceptance scenarios are defined -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (list the findings) had no scenario; US3 scenario 5 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-006 has US3-5 (:57-58) now; FR-001: US1; FR-002: US2; FR-003: US3 1-3.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :62-68: note gone, short drag, all locked, first note locked, nothing found or song not readable.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :10 (AC-1/AC-2 only cited), :20 (resizes not affected), :21 (other scope rules unchanged), :25-26 (the audition panel stays).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): MG-1565, MG-421, MG-419, MG-3113/4127 are named; :90 names the changed cursor order. Note: :91 still proposes a split that was not made.

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 49): repaired with its sentence (the Why lines of US1 and US3 are the records builder's wording; the reader gave only US2's); open until a reader has seen the repair
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Drag, walk, open, list: one flow for each requirement on the roll.
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; backlog.cap_0197.* not in gate 1's log
- [ ] No implementation details leak into specification -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): as the first box; repaired; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 37): repaired with its sentence (the Why lines of US1 and US3 are the records builder's wording; the reader gave only US2's); open until a reader has seen the repair

## Notes

- Left open for the reviewer. Product-facing names (panel and column names, the shown text) are not implementation details.
