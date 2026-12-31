# Specification Quality Checklist: Refusals and tables without a test (MG-4203)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md names codes and the table that is the subject; no function, class or source file.
- [x] Focused on user value and business needs -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:15-16, 47: a lock is a promise to the person.
- [x] Written for non-technical stakeholders -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): The stories (spec.md:45-79) are plain words.
- [x] All mandatory sections completed -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Both stories have reason, independent test and scenarios; all sections are filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): None in spec.md.
- [x] Requirements are testable and unambiguous -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): a read-only song with a broken lock of an accepted part got two codes (FR-002 and FR-003); FR-003 now says the lock is reported first, as change_walk.cpp:194-199 does; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-003 (:96-97) settles the order of the two codes, as change_walk.cpp does (checkNotePatch before approve); FR-001, 002 and 004 each have one state and one code. The missing exception in the scenario and the contract is counted in CHK008.
- [x] Success criteria are measurable -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:112-116, all countable.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:112-116 speaks of scenarios, songs, rows and events.
- [x] All acceptance scenarios are defined -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Every requirement has a scenario (spec.md:53-62, 76-79).
- [x] Edge cases are identified -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:83-86: another lock, another branch, read-only while open; the case with two hindrances is held against the box on ambiguity.
- [x] Scope is clearly bounded -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:122-125.
- [x] Dependencies and assumptions identified -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:120-125.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-001 to 004 by SC-001 and SC-002, FR-005 by SC-003, FR-006 by SC-004.
- [x] User scenarios cover primary flows -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Locked, out of date, read-only, writable again, reading the table.
- [x] Feature meets measurable outcomes defined in Success Criteria -> yes, independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, section "MG-4203 CHK009", sha256 70e3f89516, read at ee3f57000f: SC-001 backlog.r8_225.ac01 no. 760 and SC-003 governance.dispositions_note no. 3618 Passed in gate 38 (run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c); SC-002 C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md, sha256 53aa365704; SC-004 converge.md, "Comparison of the table with the registered governance tests". Before: wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-004's list is not in the evidence: the table's note (dispositions.json:3) points to evidence/dispositions-comparison.md, which main does not have; SC-001 proven (backlog.r8_225.ac01), SC-002's plants in no log. The missing list is not written by the records builder (spec folders hold no evidence files by rule): open (evidence missing) (gate 4c review 2026-12-25: open, evidence/dispositions-comparison.md (SC-004) is still not on main and SC-002's plants are in no log)
- [x] No implementation details leak into specification -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): As the first box.

## Notes

- Every box stays open for a reader who did not write the specification (lead's rule of 2026-12-22).
