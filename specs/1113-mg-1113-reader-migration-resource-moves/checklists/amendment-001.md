# Specification quality checklist: MG-1113 amendment 001

**Purpose**: check the amendment before planning | **Created**: 2026-12-12 | **Feature**: [amendments/001.md](../amendments/001.md)

- [x] No implementation details beyond the file names the brief fixes
- [x] Focused on what maintainers and the owner need
- [x] All mandatory sections completed; no open clarification markers
- [x] Requirements are testable and unambiguous
- [x] Success criteria are measurable
- [x] Acceptance scenarios are Given/When/Then for every story
- [x] Edge cases identified
- [x] Scope bounded (the header, the excluded list and the two pages stay)
- [x] Assumptions stated

## Conversion and refusals (reviewer: feature agent, evaluated 2026-12-12 against the amendment)

- [x] CHK001 Is "nothing is lost" defined as a comparison that can be repeated (what, against which commit, which hash)? [Measurability, FR-003, FR-004]
- [x] CHK002 Is the one-line form of both record kinds given exactly, including where the feature id goes? [Clarity, Clarifications, Plan "Form"]
- [x] CHK003 Is "sorted by id" defined for ids with three and four digits? [Clarity, FR-001, Edge cases]
- [x] CHK004 Does every refusal say what it names (file, line or folder)? [Completeness, FR-006, Plan table]
- [x] CHK005 Are the earlier rules that must survive listed? [Consistency, FR-007]
- [x] CHK006 Is it said what checks other than the register check do with a damaged register? [Coverage, Story 3]
- [x] CHK007 Are merges of two branches covered, including a branch that still edits an old file? [Coverage, Edge cases; added after this review]
- [x] CHK008 Is undoing the conversion described? [Recovery, Edge cases; added after this review]
- [x] CHK009 Is it clear which documents are not edited and where they are listed? [Scope, FR-009]
- [x] CHK010 Is the removal of the unused draft form stated with its reason? [Assumption]

Result: 10 of 10 after two additions to the edge cases (CHK007, CHK008).
