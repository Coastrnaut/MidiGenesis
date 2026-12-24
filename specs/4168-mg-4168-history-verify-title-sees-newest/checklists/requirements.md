# Specification Quality Checklist: history verify --title never leaves out a broken newest revision

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): The spec names commands, options, codes, exit codes and store files; the one header path (spec.md:143) names the dependency, which CHK019 asks for. No function or class name.
- [x] Focused on user value and business needs -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:35-36: the check must never say "verified" for a history whose newest step is broken.
- [x] Written for non-technical stakeholders -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): The stories (spec.md:29-84) are in the words of a person who checks and exports a history.
- [x] All mandatory sections completed -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Every story has its reason, independent test and scenarios; edge cases, requirements, criteria and assumptions are filled (spec.md:27-148).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-003 and FR-004 both applied to a record of another title that is broken too; FR-003 now limited to this title or an unreadable record, FR-004 adds the record's own problems first. The code gives only title_mismatch there (tools/evidence/history.cpp:191-196): the "own problems first" part is not built; open -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-003 (spec.md:111) now speaks only of a record of this title or an unreadable one, FR-004 (:114-115) of another title's record and puts its own problems first. The gate 2 copy builds it (tools/evidence/history.cpp:191-196: chainProblems first, then title_mismatch); the records branch code does not yet.
- [x] Success criteria are measurable -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:133-139: 5 of 5, 0 files, byte-identical.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:133-139 speaks of cases, outcomes, files and bytes.
- [x] All acceptance scenarios are defined -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-005 and FR-008 had no scenario; US1 scenarios 4 and 5 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1-4 covers FR-005, US1-5 covers FR-008 (spec.md:51-54).
- [x] Edge cases are identified -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): a JSON object without `revision`, or one that is not text, was not covered (history.cpp:129-131 treats it as empty); edge case added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): spec.md:94-95: a missing field or one that is not text counts as empty; seven further cases.
- [x] Scope is clearly bounded -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:145-148: no journal, only reading, no project or song touched.
- [x] Dependencies and assumptions identified -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:143-148 (MG-3632's layout, exit codes) and MG-2082 in the Input.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-008 and FR-009 had no scenario or criterion; scenario 5; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-008: US1-5; FR-009: US1-5 "the store is unchanged"; FR-005: US1-4; FR-001 to FR-004: US1 1-3; FR-006: US2-1; FR-007: US3. FR-010 states its own check (one list sorted by id, every row counted).
- [x] User scenarios cover primary flows -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Check, export, whole histories as before (spec.md:29-84).
- [x] Feature meets measurable outcomes defined in Success Criteria -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Gate 1's log has evidence.history_title, evidence.history_prov and backlog.cap_0484a.ac01_revision_history_tamper_evident passed; the first runs all five planted cases for verify and prov and fails unless the old filter would have said verified in each (test_history.cpp:304-345).
- [x] No implementation details leak into specification -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): As the first box.

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
