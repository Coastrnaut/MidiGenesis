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
- [ ] Requirements are testable and unambiguous
- [x] Success criteria are measurable -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:210-219 are counts and one time.
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:210-219 speaks of edits, versions, offers and files only.
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [x] Scope is clearly bounded -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:221-235 (borders to three features, archive, command line) and 155 (classic projects).
- [x] Dependencies and assumptions identified -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:221-235.

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): End of session, crash, decision, every door and the normal close (spec.md:41-139).
- [ ] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Only file, page and button names (spec.md:161-190).

## Notes

- Every box stays open for a reader who did not write the spec (lead's rule, 2026-12-22).
