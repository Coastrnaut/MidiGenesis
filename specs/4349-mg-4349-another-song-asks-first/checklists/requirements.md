# Specification Quality Checklist: Another song asks first when the song in the window is unsaved

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): ways and files named as the person sees them; no class or function
- [x] Focused on user value and business needs -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:46-53, :105-110
- [x] Written for non-technical stakeholders -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the Words section explains each term
- [x] All mandatory sections completed -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): scenarios, requirements, criteria, assumptions are there

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no marker
- [x] Requirements are testable and unambiguous -> wrong (small) on reader GG round 2 at 689a04e588, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md: after File > New, Undo and Redo give a new token (document.cpp undo/redo ++legacySeq_; mainwindow.cpp:3238), so the studio asks; Words and FR-007 now say "as long as nothing was changed, undone or redone"; open for a second look -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-007 and Words say the same about File > New; every FR gives one outcome
- [x] Success criteria are measurable -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-001 to SC-005 are counts, SC-006 yes/no per way
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no tool or library in SC-001 to SC-006
- [x] All acceptance scenarios are defined -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1 to US4 each have Given/When/Then
- [x] Edge cases are identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:123-145, 12 cases
- [x] Scope is clearly bounded -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions
- [x] Dependencies and assumptions identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-4049 and the present behaviour named (the missing neighbours were CHK022)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002 had no criterion that shows it broken; the SC-006 sentence of CHK014; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): checked FR by FR: only FR-002 had no criterion, SC-006 gives it one
- [x] User scenarios cover primary flows -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): all eight ways are in US1 to US4
- [x] Feature meets measurable outcomes defined in Success Criteria -> right before the repair, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): gate 1 log names test_other_song_asks and backlog.mg_4349.ac01..ac05 passed; open now, because SC-006 grew (a way that only opens a folder) and no named case shows that part yet (reader tick02, 2026-12-24: right)
- [x] No implementation details leak into specification -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): as "No implementation details"

## Notes

- The boxes stay open for a reader who did not write the spec (lead ruling 2026-12-22).
