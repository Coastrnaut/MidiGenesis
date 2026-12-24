# Specification Quality Checklist: Marked music stays marked (MG-4340)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs)
- [ ] Focused on user value and business needs
- [ ] Written for non-technical stakeholders
- [ ] All mandatory sections completed

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain
- [ ] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the definition against US1/AC3 on offline variations; repaired as CHK001; open for a second look
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (an import over a marked song asks, and stops without an answer) had no scenario; US2 scenario 4 added (lead); open for a second look
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; its tests are not in gate 1's log
- [ ] No implementation details leak into specification

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.

- [x] **Which public page names this behaviour, and does it change with this feature?** docs/guides/privacy-security.md (exports are complete); it changes with MG-4342 in the same batch. -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): docs/guides/privacy-security.md, 'What a mark does not do', says it
