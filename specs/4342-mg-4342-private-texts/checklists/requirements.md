# Specification Quality Checklist: Public texts say what is true (MG-4342)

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
- [ ] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 demanded on every page the limits of MG-4303 FR-008 (stage 2) while forbidding to describe stage 2; FR-008 taken out of FR-001, the command line page links to it; open for a second look
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; its tests are not in gate 1's log; the consent sentence is still to be built (a263)
- [ ] No implementation details leak into specification

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.

- [x] **Which public page names this behaviour, and does it change with this feature?** All pages in the table of its specification; that is the feature. -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the pages of its table were opened: privacy-security.md:180-216, ai-composer.md:1201-1203, docs/mcp/README.md:215-229, docs/cli/README.md:3445-3472
