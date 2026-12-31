# Specification Quality Checklist: Marked music stays marked (MG-4340)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): No file, class or function in spec.md:1-94.
- [x] Focused on user value and business needs -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :26-28: music stays private when bars are inserted or the part is copied.
- [x] Written for non-technical stakeholders -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): US1 (:26) gives an example with bar numbers; US2 and US3 are plain.
- [x] All mandatory sections completed -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Three stories, each with reason, test and scenarios; US2 has no sentence of its own, but :41 tells the use.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): None.
- [x] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the definition against US1/AC3 on offline variations; repaired as CHK001; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 171): repaired with its sentence; open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] Success criteria are measurable -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :88-90: at least 10 kinds of edit and 100%, 0 changed bytes, each planted fault.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Edits, exports and bytes only.
- [x] All acceptance scenarios are defined -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (an import over a marked song asks, and stops without an answer) had no scenario; US2 scenario 4 added (lead); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-006 has US2-4 (:50) now; FR-001: US1 1-2; FR-002: US1-3; FR-003: US1-4; FR-004: US2-1; FR-005: US2-2; FR-007: US3.
- [x] Edge cases are identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :67-69: marked track deleted, all marked bars deleted, a copy too short to be recognised, with what covers it.
- [x] Scope is clearly bounded -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :19-20 (nothing left out of exports, a MIDI file carries no mark); rules in MG-4303 (:11).
- [x] Dependencies and assumptions identified -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): :94 names where the check sits and why; MG-4303 for every rule.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001/002: SC-001; FR-003: US1-4; FR-004, FR-008: SC-002; FR-005: US2-2; FR-006: US2-4; FR-007: US3-1.
- [x] User scenarios cover primary flows -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Edit and copy, export and import, taking over an answer.
- [x] Feature meets measurable outcomes defined in Success Criteria (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6405, 6406, 6408-6410, 6440 Passed; SC-003 by T012. Earlier note:) -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; its tests are not in gate 1's log
- [x] No implementation details leak into specification -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): As the first box.

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.

- [x] **Which public page names this behaviour, and does it change with this feature?** docs/guides/privacy-security.md (exports are complete); it changes with MG-4342 in the same batch. -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): docs/guides/privacy-security.md, 'What a mark does not do', says it
