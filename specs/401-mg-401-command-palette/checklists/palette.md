# Command Palette Requirements Checklist: MG-401 Command palette

**Purpose**: Unit tests for the requirements of the command palette (availability, keyboard, aliases, regression,
privacy)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 - Is the set of listed commands defined (window commands of the keyboard map, plus studio2 shell commands)? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all keyboard operations of the palette enumerated? [Completeness, Spec §FR-006, contracts]
- [x] CHK003 - Are unavailability reasons specified per command class? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK004 - Is the ranking order specified with explicit scores and tie-breaks? [Clarity, contracts/palette-contract.md]
- [x] CHK005 - Is "available" defined precisely (enabled and visible now; dispatcher accepts)? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "music terminology" made concrete with a minimum alias count and examples? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 - Is Ctrl+K consistent with the IA and free in the keyboard map? [Consistency, research, Assumptions]
- [x] CHK008 - Is running from the palette required to use the same command object as the menu? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-004 measurable (state matrix, 20 queries top 3)? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are empty query, no match and self-exclusion specified? [Edge Case, Spec Edge Cases]
- [x] CHK011 - Is rebinding reflected in shown shortcuts? [Coverage, Edge Cases]
- [x] CHK012 - Is the read-only workspace state included in the availability matrix? [Coverage, Spec §SC-001]

## Privacy, Network, Control

- [x] CHK013 - Is "no stored history and no network" required? [Privacy, Spec §FR-007]
- [x] CHK014 - Is it explicit that the palette opens only on the person's request? [Control, Clarifications]

## Accessibility

- [x] CHK015 - Are spoken names for field, list and rows (including availability) required? [Accessibility, Spec §FR-006]
- [x] CHK016 - Is focus restoration after closing specified? [Accessibility, Spec §FR-001]

## Evidence and Regression

- [x] CHK017 - Are keyboard map, focus traversal and naming suites required to pass with the new command? [Regression, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; honest save header, explicit-apply inspector, parity-tested dock consolidation, non-modal notifications and single-run command palette cross-checked against tests.
