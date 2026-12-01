# Accessible Naming Requirements Checklist: MG-529

**Purpose**: Unit tests for the MG-529 requirements (actionable names, track colours, toggles, statuses, table headings, dialogs)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied. It does not mean the implementation is done. Items are generated unchecked. Audience: reviewer. Depth: standard.

## Requirement Completeness

- [x] CHK001 - Is "actionable control" enumerated by widget kind, including custom widgets? [Completeness, Clarifications]
- [x] CHK002 - Is each of the six requested subjects (buttons, track colours, toggles, role statuses, table headings, dialogs) covered by at least one requirement? [Completeness, Spec §FR-001..FR-005]
- [x] CHK003 - Are all parts of a track description listed, with their order? [Completeness, Spec §FR-005, US2]
- [x] CHK004 - Is the inventory extension (spoken name, computed gap) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "actionable name" quantified (minimum length, letter present, no role repetition, no mnemonic marker)? [Clarity, Spec §FR-001]
- [x] CHK006 - Is the "spoken name" source defined unambiguously? [Clarity, Clarifications]
- [x] CHK007 - Is the scope of duplicate detection defined, including case sensitivity, visibility and owner? [Clarity, Clarifications]
- [x] CHK008 - Are colour words defined as approximate, with their hue families and lightness terms? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is moving status captions into descriptions consistent with MG-537 owning live announcements? [Consistency, Spec §Non-goals]
- [x] CHK010 - Is the track swatch consistent with the MG-410 palette rule (colour by stable ID, label always shown)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 measurable from automated output with stated counts? [Measurability, Spec §SC]
- [x] CHK012 - Is every planted defect kind in SC-003 traceable to a rule in FR-001..FR-004? [Traceability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are hidden tab pages, disabled controls and empty status labels addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the handling of defects in files owned by the concurrent playback work defined, including protection against stale exclusions? [Coverage, Clarifications]
- [x] CHK015 - Is the effect of a theme change on track colour words specified? [Coverage, Spec §US2 scenario 3]

## Non-Functional, Privacy and Evidence

- [x] CHK016 - Is it stated that no song data, network or persistence is involved, and that the core part stays Qt-free? [Assumption, Spec §NFR-001]
- [x] CHK017 - Is it explicit that the scan is automation and that Narrator review belongs to MG-540? [Assumption, Spec §Assumptions]
- [x] CHK018 - Are regression obligations toward the MG-119 smoke test, the MG-302 inventory and the MG-309/MG-310 checks stated? [Coverage, Spec §FR-007, NFR-002]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; keymap conflicts, focus regions and label naming policy cross-checked against the GUI tests after merging with MG-512..516.
