# Specification Quality Checklist: Refusals and tables without a test (MG-4203)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs)
- [ ] Focused on user value and business needs
- [ ] Written for non-technical stakeholders
- [ ] All mandatory sections completed

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain
- [ ] Requirements are testable and unambiguous -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): a read-only song with a broken lock of an accepted part got two codes (FR-002 and FR-003); FR-003 now says the lock is reported first, as change_walk.cpp:194-199 does; open for a second look
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-004's list is not in the evidence: the table's note (dispositions.json:3) points to evidence/dispositions-comparison.md, which main does not have; SC-001 proven (backlog.r8_225.ac01), SC-002's plants in no log. The missing list is not written by the records builder (spec folders hold no evidence files by rule): open (evidence missing)
- [ ] No implementation details leak into specification

## Notes

- Every box stays open for a reader who did not write the specification (lead's rule of 2026-12-22).
