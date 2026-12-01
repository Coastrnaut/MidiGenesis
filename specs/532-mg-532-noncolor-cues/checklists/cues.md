# Noncolor Cue Requirements Checklist: MG-532 Noncolor cues

**Purpose**: Reviewer-owned requirements-quality review of noncolour cues and the simulated-vision acceptance
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied, not that code is
done. Generated unchecked; `/speckit-implement` reads but never toggles these markers. Depth: standard; audience: lead.

## Requirement Completeness

- [x] CHK001 - Are all three categories of the scope (locks, proposal status, layers) mapped to concrete surfaces? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Is each surface's state list complete (e.g. muted and solo lane badges, locked+selected note)? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Are the five simulated views named exactly (model, severity, greyscale definition)? [Completeness, Spec §Clarifications]
- [x] CHK004 - Is the documentation deliverable (cue table, method, measured minima, limits) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "distinguishable" quantified (pixel share and colour-difference threshold)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is it clear which cue kinds count (outline, pattern, text badge) and that alpha dimming does not? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "icons" defined for this feature (text badges and patterns, no bitmap set)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Are the timeline's clip and marker lock cues consistent with the roll's note lock cue (dashed outline)? [Consistency, Spec §FR-003]
- [x] CHK009 - Is the overlay status vocabulary consistent with MG-444's stored words? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-002 be measured per surface, per pair and per view without human judgement? [Measurability, Spec §SC-002]
- [x] CHK011 - Is a negative control (planted identical pair) required so the check cannot pass vacuously? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are all three themes (light, dark, high contrast) in scope for the rendered check? [Coverage, Gap]
- [x] CHK013 - Is the handling of defects on surfaces this feature may not edit (roll) specified? [Edge Case, Spec §Clarifications]

## Non-Functional Requirements

- [x] CHK014 - Is it stated that cues are view state and nothing changes the song, locks or revisions? [Non-Functional, Spec §NFR-001]
- [x] CHK015 - Is "no network" stated? [Non-Functional, Spec §NFR-001]
- [x] CHK016 - Is the regression expectation for existing roll and timeline tests stated? [Non-Functional, Spec §NFR-002]

## Dependencies and Assumptions

- [x] CHK017 - Is the read-only dependency on the MG-410/MG-530 piano-roll module and its file boundary recorded? [Dependency, Spec §Dependency]
- [x] CHK018 - Is the limitation "simulation is not observation of people" recorded? [Assumption, Spec §FR-006]

## Notes

- Agent note: CHK012 was a gap; the plan renders the board in light, dark and high-contrast themes. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; labelled ACTUAL/LOGICAL/MOCK audio gate, keyboard-equivalent arrangement, noncolour cue catalogue, token-based live contrast audit and four-scale DPI clip scan cross-checked against tests.
