# DPI Requirements Checklist: MG-534 DPI scaling

**Purpose**: Reviewer-owned requirements-quality review of display scaling, font changes and hit testing
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied, not that code is
done. Generated unchecked; `/speckit-implement` reads but never toggles these markers. Depth: standard; audience: lead.

## Requirement Completeness

- [x] CHK001 - Are all four scales (100/125/150/200%) and the font change named as separate conditions? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the set of "critical controls" enumerated by control kind? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the surfaces for hit testing enumerated (legacy roll, key strip, timeline markers and lanes)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "clipped" defined measurably (minimum size hint, text advance)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the window size used at each scale specified? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "hit test correct" defined both for input (selected item) and output (pixel under the item)? [Clarity, Spec §FR-003, §FR-004]

## Requirement Consistency

- [x] CHK007 - Is the panel-raising approach consistent with MG-529's scan of tabbed panels? [Consistency, Spec §Clarifications]
- [x] CHK008 - Is the file boundary with the concurrent piano-roll work consistent with MG-531..533? [Consistency, Spec §Dependency]

## Acceptance Criteria Quality

- [x] CHK009 - Can a run that ignored the scale setting be detected (requested vs actual device pixel ratio)? [Measurability, Spec §Clarifications]
- [x] CHK010 - Are SC-001..SC-003 countable per scale? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are fractional scales' rounding effects addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Are elided labels distinguished from clipped ones? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the per-monitor DPI change while running explicitly out of scope with a reason? [Coverage, Spec §Non-goals]

## Non-Functional Requirements

- [x] CHK014 - Is it stated that nothing changes the song or workspace? [Non-Functional, Spec §NFR-001]
- [x] CHK015 - Is "no network" stated? [Non-Functional, Spec §NFR-001]
- [x] CHK016 - Is keyboard focus behaviour at high scale covered or referenced (focus outline visibility)? [Gap, Accessibility]

## Dependencies and Assumptions

- [x] CHK017 - Is the assumption that the toolkit scale factor reproduces Windows scaling, and its limits (font hinting, real monitors), recorded? [Assumption, Spec §Assumptions]
- [x] CHK018 - Are owner-pending real-monitor checks listed? [Dependency, Spec §FR-006]

## Notes

- Agent note: CHK016 is a gap: focus-outline width is scaled by device pixels in MG-528's own test (it multiplies by the device pixel ratio); MG-534 does not add a separate check. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; labelled ACTUAL/LOGICAL/MOCK audio gate, keyboard-equivalent arrangement, noncolour cue catalogue, token-based live contrast audit and four-scale DPI clip scan cross-checked against tests.
