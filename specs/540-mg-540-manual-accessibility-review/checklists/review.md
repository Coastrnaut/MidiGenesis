# Manual accessibility review Requirements Quality Checklist: MG-540

**Purpose**: Reviewer check of the requirements for the owner Narrator and high-contrast walkthrough preparation
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it is not implementation
completion. Left unchecked for the lead. Defaults (no interaction): depth Standard, audience reviewer, focus evidence
honesty and walkthrough completeness.

## Requirement Completeness

- [x] CHK001 - Are the journeys covered by the Narrator scripts enumerated with their source features? [Completeness, Spec §FR-001]
- [x] CHK002 - Are both the studio High contrast theme and a Windows contrast theme in scope, with how each is switched on? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the mandatory fields of every script listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the record fields and the naming rule for records specified? [Completeness, Spec §FR-005, §Clarifications]
- [x] CHK005 - Are limitation categories defined so an empty category is detectable? [Completeness, Spec §FR-006, §SC-003]

## Requirement Clarity

- [x] CHK006 - Is "expected announcement" defined by observable properties (role and accessible name) rather than free text? [Clarity, Spec §FR-004]
- [x] CHK007 - Is a "valid record" defined precisely enough to be machine-checked? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are forbidden claims given as concrete examples or pattern classes? [Clarity, Spec §FR-007]

## Evidence Honesty

- [x] CHK009 - Is it explicit that no agent performs or reports the walkthrough? [Honesty, Spec §Dependency, §Non-goals]
- [x] CHK010 - Is automated evidence required to carry its class label wherever it is cited? [Consistency, Spec §FR-008]
- [x] CHK011 - Are partial or unavailable walkthroughs (Narrator missing, steps skipped) given a defined status? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is the relationship to the MG-315 A1..A8 results (unchanged, pending) stated? [Consistency, Spec §Clarifications]

## Coverage and Scenarios

- [x] CHK013 - Are keyboard-only steps (keys to press) required for every Narrator step? [Coverage, Spec §FR-003]
- [x] CHK014 - Are both shells addressed for window-level controls in the announcement check? [Coverage, Spec §Clarifications]
- [x] CHK015 - Is drift of the studio after a record (source revision kept) addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy

- [x] CHK016 - Is the absence of personal data and user-profile paths in records required? [Privacy, Spec §NFR-002]
- [x] CHK017 - Is a non-owner record tied to a pseudonym and consent record? [Privacy, Spec §Edge Cases]
- [x] CHK018 - Is the negative self-test required to cover each forbidden class? [Measurability, Spec §SC-004]

## Notes

- No gaps requiring spec changes were found during generation.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; Narrator, high-contrast, FastPass and owner keyboard passes stay owner-pending
