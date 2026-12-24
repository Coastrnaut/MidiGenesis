# Specification Quality Checklist: A merge limited to a track or bars keeps the rest of the draft mergeable

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): commands, codes and file kinds are public names; no class or function in the requirements
- [x] Focused on user value and business needs -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:60-65, :120-126, :170-176 (lost changes, settled questions, deleted drafts)
- [x] Written for non-technical stakeholders -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): stories told by what the person does; reply fields stay in FR-004 to FR-007
- [x] All mandatory sections completed -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): all sections are there

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no marker in the file
- [x] Requirements are testable and unambiguous -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the clarification said "hashes" where FR-006 and data-model say numbers, and FR-005/US2-3 refused a track missing in "the song" (one only the draft has must merge); now "numbers" and "in either song"; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-005 (:234) and US2-3 (:115) both say \"in either song\"; clarification :36 and :203 say version ids, item names and numbers, as FR-006 and data-model.md:18 (no hash). The first answer (:24, a hash) is marked as replaced.
- [x] Success criteria are measurable -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): all counts, SC-001 to SC-009
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no tool named; the planted faults of SC-007 are described in words
- [x] All acceptance scenarios are defined -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1 9, US2 3, US3 4, US4 4, US5 3 scenarios
- [x] Edge cases are identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:189-210, also undo, project file, three branches
- [x] Scope is clearly bounded -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-4371 owns what is left out, FR-016
- [x] Dependencies and assumptions identified -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Input and Assumptions (the wrong word on MG-508 is CHK026)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-011 (older versions open and merge such a song) had no criterion; SC-010 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-011 has SC-010. FR-012 and FR-015 have edge cases with a result (:203-207) and US1-7; FR-014 is measured by SC-003 and the text of US2. Note: no scenario shows FR-014's refusal text by itself.
- [x] User scenarios cover primary flows -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): command line, window, older songs and clean-up each have a story
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): no test named mg4263 is in gate 1's log; after gate 2
- [x] No implementation details leak into specification -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): as "No implementation details"

## Notes

- Boxes stay open (rule of 2026-12-22 21:00): a reader who did not write the spec judges them.
- Author's read: no [NEEDS CLARIFICATION] markers; product names (command options, reasons `outside_scope`,
  `earlier_partial`, `unclear`) are product-facing, not implementation details.
