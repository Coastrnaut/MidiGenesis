# Accessibility gate Requirements Quality Checklist: MG-541

**Purpose**: Reviewer check of the gate's requirements
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; left unchecked for the
lead. Defaults: depth Standard, audience reviewer, focus keyboard traps, colour-only status, claims.

## Requirement Completeness

- [ ] CHK001 - Is "both modes" defined (which shells) so the gate's coverage is testable? [Clarity, Spec §Dependency]
- [ ] CHK002 - Are the scanned surfaces (docks, workspace pages, dialogs) enumerated? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is a keyboard trap defined by an observable rule (Tab and Shift+Tab)? [Clarity, Spec §FR-001]
- [ ] CHK004 - Is the Space behaviour specified both for buttons and for non-button focus? [Completeness, Spec §FR-002]
- [ ] CHK005 - Are all three themes required for colour-only and contrast checks? [Completeness, Spec §FR-003, §FR-004]

## Requirement Clarity

- [ ] CHK006 - Is the critical/advisory boundary stated? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the text scope of the claims checker defined, including exclusions and exempt sections? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Are negated sentences explicitly allowed so honest limitations do not fail? [Edge Case, Spec §Edge Cases]

## Evidence Honesty

- [ ] CHK009 - Is it explicit that the owner walkthrough rows stay pending and are not reported as results? [Honesty, Spec §FR-007, §NFR-002]
- [ ] CHK010 - Is "not performed (reason)" defined for unavailable owner tools? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Are automated results required to carry their evidence class? [Consistency, Spec §NFR-002]

## Consistency and Dependencies

- [ ] CHK012 - Is the reuse of MG-529/532/533 checks consistent with their own thresholds (no relaxed copy)? [Consistency, Spec §FR-003..FR-005]
- [ ] CHK013 - Is the relationship to MG-315 A1..A8 (unchanged) stated? [Consistency, Spec §Clarifications]
- [ ] CHK014 - Is failure behaviour (gate test fails on any critical finding) specified? [Measurability, Spec §FR-008]
- [ ] CHK015 - Are offline operation and pinned system preferences required? [Non-functional, Spec §NFR-001]

## Notes

- No gaps requiring spec changes were found during generation.
