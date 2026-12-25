# Specification Quality Checklist: Recovery counts a record without its line break (MG-4202)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md names the file type, what a record holds and times; no function, class or source file.
- [x] Focused on user value and business needs -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:16-19: a person gets an older song although the newer one is on the disk.
- [x] Written for non-technical stakeholders -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Context and stories (spec.md:13-75) are plain words.
- [x] All mandatory sections completed -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Both stories have reason, independent test and scenarios; all further sections are filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): None in spec.md.
- [x] Requirements are testable and unambiguous -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-001 to FR-006 (spec.md:91-97) each have one meaning; the missing length 0 is held against CHK001.
- [x] Success criteria are measurable -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:107-110: 6 of 6, 5 of 5, 10 seconds, one named failure.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:107-110 speaks of files, songs and seconds.
- [x] All acceptance scenarios are defined -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Every new behaviour has a scenario (spec.md:48-55, 69-75).
- [x] Edge cases are identified -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:79-85, seven cases.
- [x] Scope is clearly bounded -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-006 and Assumptions (spec.md:97, 114-117).
- [x] Dependencies and assumptions identified -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:114-117 and MG-3913 in the clarifications.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-006's first half had no criterion though test_project.cpp:141-150 compares the bytes; SC-002 now says an autosave writes the same bytes; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001/003: US1 1-4; FR-002: US1 2 and edge :81-84; FR-004: US2 1; FR-005: SC-003; FR-006: SC-002 (:108, same bytes) and US2 2 (:71, nothing offered as before).
- [x] User scenarios cover primary flows -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Offer at the start, import, damaged files.
- [x] Feature meets measurable outcomes defined in Success Criteria (reader acac, 2026-12-23: right) -> undecidable, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-001..003 proven (test_project, test_ws_cli, test_recovery_journal_kept passed in gate 1); SC-004 (old rule put back) only as a note in tasks.md:40-41, no log (reader tick00, 2026-12-24: right)
- [x] No implementation details leak into specification -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): As the first box.

## Notes

- The boxes stay open. A reader who did not write the specification judges them.
