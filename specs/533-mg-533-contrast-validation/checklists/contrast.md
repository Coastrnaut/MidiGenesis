# Contrast Requirements Checklist: MG-533 Contrast validation

**Purpose**: Reviewer-owned requirements-quality review of the theme contrast audit
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied, not that code is
done. Generated unchecked; `/speckit-implement` reads but never toggles these markers. Depth: standard; audience: lead.

## Requirement Completeness

- [x] CHK001 - Is every text role the studio draws (window, input, alternate rows, buttons, selected, tooltip, placeholder, links) listed in the audit scope? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the nontext pairs (focus/selection indicator, control borders, canvas grid and focus) listed? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all four exception kinds documented with a reason? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Are the targets numeric and the rounding rule stated (unrounded thresholds)? [Clarity, Spec §Assumptions]
- [x] CHK005 - Is the colour group audited (active vs disabled) specified? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the mapping difference for the highlight role (focus token) explained? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Are the studio themes consistent with the MG-312 token values (no second set of colours)? [Consistency, Spec §FR-001]
- [x] CHK008 - Is the high-contrast behaviour expected by existing tests (black base) preserved? [Consistency, Spec §NFR-002]

## Acceptance Criteria Quality

- [x] CHK009 - Can "document matches live audit" be checked mechanically (exact table comparison)? [Measurability, Spec §SC-002]
- [x] CHK010 - Is the forbidden-claim wording defined so it can be scanned? [Measurability, Spec §SC-003, §Clarifications]
- [x] CHK011 - Is a negative control (a failing palette is reported) required? [Measurability, Gap]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are all three themes covered, including switching back and forth? [Coverage, Spec §US1]
- [x] CHK013 - Is the Windows contrast-theme override described as documented rather than measured? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Is it stated that themes are per-user presentation and never change the song or workspace? [Non-Functional, Spec §Dependency]
- [x] CHK015 - Is "no network" stated? [Non-Functional, Spec §NFR-001]
- [x] CHK016 - Is regression coverage for existing focus-outline and naming tests named? [Non-Functional, Gap]

## Dependencies and Assumptions

- [x] CHK017 - Is the read-only use of the piano-roll module (token file, ratio formula) recorded? [Dependency, Spec §NFR-001]
- [x] CHK018 - Is the statement "design targets, not conformance" present in requirements and evidence? [Assumption, Spec §FR-006]

## Notes

- Agent note: CHK011 and CHK016 were gaps; the plan adds a planted failing palette and runs the focus-traversal, naming and studio suites. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; labelled ACTUAL/LOGICAL/MOCK audio gate, keyboard-equivalent arrangement, noncolour cue catalogue, token-based live contrast audit and four-scale DPI clip scan cross-checked against tests.
