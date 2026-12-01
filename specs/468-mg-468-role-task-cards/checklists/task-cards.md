# Requirements Quality Checklist: MG-468 Role task cards

**Purpose**: Reviewer-owned unit tests for the MG-468 requirements (durable sources, honest unknowns, read-only, access)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is
done. Generated unchecked; left for the lead. Defaults (autonomous run): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 - Is every card field (assignment, tracks/bars, provider/model, status, budget, last result) tied to a named stored record? [Completeness, Spec §FR-002..FR-006, Dependency]
- [x] CHK002 - Is the rule for choosing a model label among several records specified? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the meaning of "allowed calls" and "attempts" defined without implying a remaining-budget estimate? [Completeness, Spec §Clarifications, §FR-005]
- [x] CHK004 - Is "last result" defined (which candidate, what counts) for tasks with several candidates? [Completeness, Spec §FR-006, Assumptions]

## Requirement Clarity

- [x] CHK005 - Are the exact wordings for mock providers, unrecorded models and offline tasks specified? [Clarity, Spec §FR-003, User Story 2]
- [x] CHK006 - Is "usage unknown" defined so no number is ever shown for such attempts? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the currency label source specified, including the case where none is recorded? [Clarity, Gap]

## Requirement Consistency

- [x] CHK008 - Are state words and symbols consistent with the MG-467 cue table (no shared symbols)? [Consistency, Spec §FR-010]
- [x] CHK009 - Is the role filter consistent with the role catalog's role ids? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK010 - Does SC-001 describe an oracle independent of the card builder? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "zero writes" measurable over named record families? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are no-workspace, no-session and unreadable-session outcomes specified? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is a candidate that fails verification addressed? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is the "request may have been sent" case (dispatch intent, uncertain) covered? [Coverage, Spec §FR-004]
- [x] CHK015 - Is a change of a stored record after first display addressed (regenerated, not cached)? [Coverage, Spec §FR-011]

## Non-Functional Requirements

- [x] CHK016 - Are keyboard access, accessible names and a text listing required for all cards? [Accessibility, Spec §FR-010, §SC-004]
- [x] CHK017 - Is privacy addressed (no prompt text, transcripts, credentials, paths)? [Privacy, Spec §Non-goals]
- [x] CHK018 - Is the absence of network access and work start a stated requirement? [Security, Spec §FR-009]
- [x] CHK019 - Is a bound stated for sessions with many tasks? [Scale, Gap]

## Dependencies and Assumptions

- [x] CHK020 - Are dependencies on MG-357/359/360, MG-339..341, MG-485 and MG-363 documented? [Dependency, Spec §Dependency]
- [x] CHK021 - Is the decision to show opaque provider profile ids (not display names) recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; reads stored records only; panels undocked pending MG-481 integration
