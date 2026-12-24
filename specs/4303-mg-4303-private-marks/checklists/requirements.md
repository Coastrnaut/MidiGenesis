# Specification Quality Checklist: Real private marks (MG-4303)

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
- [ ] Requirements are testable and unambiguous -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 against the clarification, and the AI definition left out an approved server on another computer of the network (providersettings.cpp:376-381); both repaired (lead 2026-12-23); open for a second look -> spec.md:34 now gives both cases of New song with AI (lead 2026-12-23); the new-song case beside a marked song has no test yet (tests/gui/test_private_routes.cpp has r3_create only for the inside case): open, given to a263 by the lead
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): stage 2's needs differed at spec.md:435 and :439; repaired as CHK030; open for a second look

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-029 had no scenario or criterion and could not be seen in stage 1; FR-029 split by stage (lead); open for a second look
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria -> undecidable, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): after gate 2; no private.* test in gate 1's log
- [ ] No implementation details leak into specification

## Notes

- Every box is open on purpose (lead's ruling of 2026-12-22): a reader who didn't write the specification judges them.
