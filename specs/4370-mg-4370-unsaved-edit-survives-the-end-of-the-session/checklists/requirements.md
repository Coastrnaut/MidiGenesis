# Specification Quality Checklist: An edit that could not be saved survives the end of the session

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No class or function names in spec.md; the places are named as folders in plain words (spec.md:170-171).
- [x] Focused on user value and business needs -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:15-18 and 46: work that is lost without a word.
- [x] Written for non-technical stakeholders -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Written in plain words throughout, with "unsaved edits" defined at spec.md:20-21.
- [x] All mandatory sections completed -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:39-235 fills every section.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): No such marker in spec.md.
- [x] Requirements are testable and unambiguous -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-010 did not say whose kept edit Undo and "Close anyway" delete; now only this session's (lead 2026-12-23); open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 327): repaired with its sentence (row 327 with lead decision 1); open until a reader has seen the repair (reader tick02, 2026-12-24: right)
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:210-219 are counts and one time.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:210-219 speaks of edits, versions, offers and files only.
- [x] All acceptance scenarios are defined -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): US3 scenario 6 had no When, and FR-007 and FR-006's quiet window had none; scenario 6 given a When, US1 scenario 4 names "Recover song", US4 scenario 3 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US3-6 has its When, US1-4 names \"Recover song\" (FR-007), US4-3 the window that asks nothing (FR-006). Each choice, both doors, read-only and the normal close have one.
- [x] Edge cases are identified -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): the end after "Put them back" on a new branch was missing; added as CHK014; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :145-161: cancelled log-off, signal twice, stored after all, several sessions, end after \"Put them back\", damaged file, other song, version gone, other branch, second window, damaged song, classic project and two known limits.
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:221-235 (borders to three features, archive, command line) and 155 (classic projects).
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:221-235.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-007 had no scenario or criterion; US1 scenario 4 now names it; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 330): repaired with its sentence (row 327 with lead decision 1); open until a reader has seen the repair (reader tick02, 2026-12-24: right)
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): End of session, crash, decision, every door and the normal close (spec.md:41-139).
- [x] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): after gate 2; no mg4370 test in gate 1's log (converge.md:33-39) (reader R167, 2026-12-24: right; SC-001..006 tests passed in gate 2 per converge.md:27-34, each of the 8 plants red in spec-handover/MG-4370-plants-run-2026-12-24/results.tsv:2-9)
- [x] No implementation details leak into specification -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Only file, page and button names (spec.md:161-190).

## Notes

- Every box stays open for a reader who did not write the spec (lead's rule, 2026-12-22).
