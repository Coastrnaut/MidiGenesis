# Requirements Quality Checklist: MG-470 Timeline task events

**Purpose**: Reviewer-owned unit tests for the MG-470 requirements (exact region selection, details, alignment, access)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is
done. Generated unchecked; left for the lead. Defaults (autonomous run): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 - Is "exact region" defined in terms of bars and tracks of the stored assignment? [Completeness, Spec §FR-004]
- [x] CHK002 - Are the details shown after a selection enumerated (assignment, scope, provider/model, status, budget, last result; candidate for markers)? [Completeness, Spec §User Story 2]
- [x] CHK003 - Is the source of proposal markers (stored candidates) and their placement defined? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK004 - Is alignment with the arrangement timeline (same axis, scroll and zoom) required? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 - Is the whole-song span defined unambiguously? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the stacking order of overlapping markers and bars defined? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK007 - Is the behaviour for a scope that names no tracks stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the selection consistent with the existing range selection used by the timeline and roll? [Consistency, Spec §Dependency]
- [x] CHK009 - Are state words and symbols consistent with the shared cue table? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 - Can "every pixel resolves to the drawn event" be measured objectively? [Measurability, Spec §SC-001]
- [x] CHK011 - Is SC-002 stated as an equality between selected and stored regions? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are unresolvable selections (unknown tracks, out-of-range bars) specified without widening or clipping? [Coverage, Spec §Edge Cases, §FR-004]
- [x] CHK013 - Are no-workspace, no-session and unreadable-session states specified? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is the effect of a song change on the strip and on old selections addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Are keyboard operation and an accessible description required? [Accessibility, Spec §FR-006, §SC-004]
- [x] CHK016 - Is a minimum pointer target for markers specified? [Accessibility, Spec §FR-003]
- [x] CHK017 - Is "no colour-only cue" required for markers (letter) and bars (symbol and word)? [Accessibility, Spec §FR-005]
- [x] CHK018 - Is the absence of writes, starts and network access required (the selection is view state only)? [Security, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK019 - Are dependencies on MG-468 cards and MG-432..436 timeline features documented? [Dependency, Spec §Dependency]
- [x] CHK020 - Is the "separate strip placed by a host" decision recorded with its owner? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; reads stored records only; panels undocked pending MG-481 integration
