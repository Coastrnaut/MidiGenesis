# Requirements Quality Checklist: MG-468 Role task cards

**Purpose**: Reviewer-owned unit tests for the MG-468 requirements (durable sources, honest unknowns, read-only, access)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is
done. Generated unchecked; left for the lead. Defaults (autonomous run): depth standard, audience reviewer.

## Requirement Completeness

- [ ] CHK001 - Is every card field (assignment, tracks/bars, provider/model, status, budget, last result) tied to a named stored record? [Completeness, Spec §FR-002..FR-006, Dependency]
- [ ] CHK002 - Is the rule for choosing a model label among several records specified? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the meaning of "allowed calls" and "attempts" defined without implying a remaining-budget estimate? [Completeness, Spec §Clarifications, §FR-005]
- [ ] CHK004 - Is "last result" defined (which candidate, what counts) for tasks with several candidates? [Completeness, Spec §FR-006, Assumptions]

## Requirement Clarity

- [ ] CHK005 - Are the exact wordings for mock providers, unrecorded models and offline tasks specified? [Clarity, Spec §FR-003, User Story 2]
- [ ] CHK006 - Is "usage unknown" defined so no number is ever shown for such attempts? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the currency label source specified, including the case where none is recorded? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK008 - Are state words and symbols consistent with the MG-467 cue table (no shared symbols)? [Consistency, Spec §FR-010]
- [ ] CHK009 - Is the role filter consistent with the role catalog's role ids? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK010 - Does SC-001 describe an oracle independent of the card builder? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is "zero writes" measurable over named record families? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are no-workspace, no-session and unreadable-session outcomes specified? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is a candidate that fails verification addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the "request may have been sent" case (dispatch intent, uncertain) covered? [Coverage, Spec §FR-004]
- [ ] CHK015 - Is a change of a stored record after first display addressed (regenerated, not cached)? [Coverage, Spec §FR-011]

## Non-Functional Requirements

- [ ] CHK016 - Are keyboard access, accessible names and a text listing required for all cards? [Accessibility, Spec §FR-010, §SC-004]
- [ ] CHK017 - Is privacy addressed (no prompt text, transcripts, credentials, paths)? [Privacy, Spec §Non-goals]
- [ ] CHK018 - Is the absence of network access and work start a stated requirement? [Security, Spec §FR-009]
- [ ] CHK019 - Is a bound stated for sessions with many tasks? [Scale, Gap]

## Dependencies and Assumptions

- [ ] CHK020 - Are dependencies on MG-357/359/360, MG-339..341, MG-485 and MG-363 documented? [Dependency, Spec §Dependency]
- [ ] CHK021 - Is the decision to show opaque provider profile ids (not display names) recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
