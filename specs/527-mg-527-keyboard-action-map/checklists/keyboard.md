# Keyboard Action Map Requirements Checklist: MG-527

**Purpose**: Unit tests for the MG-527 requirements (keyboard reachability, conflict detection, editable bindings)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied; it does not mean the implementation is done. Generated unchecked; audience reviewer, depth standard.

## Requirement Completeness

- [x] CHK001 - Is the set of "critical" commands enumerated or defined by a rule that can be applied to the live window? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 - Are all four conflict kinds defined with the scopes in which each applies? [Completeness, Spec §FR-005]
- [x] CHK003 - Is the reserved-key list stated completely, including why each key is reserved? [Completeness, Spec §US3 scenario 3]
- [x] CHK004 - Are requirements present for reopening every one of the 14 panels, not only the 12 without a command? [Completeness, Spec §FR-004, SC-001]
- [x] CHK005 - Is keyboard track switching specified with the exact key and outcome? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Is "keyboard path" defined precisely (shortcut, else access-key chain) with an example format? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "panel scope" overlap with window scope explicitly defined as a conflict? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK008 - Are refusal messages required to name both the reason and the other command? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 - Are the new access keys (Transport Alt+N, Generators export Alt+X) consistent with FR-005's zero-conflict requirement for every panel? [Consistency, Spec §FR-003, FR-005]
- [x] CHK010 - Do the reserved F6/Shift+F6 keys align with MG-528's planned pane cycling? [Consistency, Assumption]
- [x] CHK011 - Is the "clearing is always allowed" rule consistent with "every critical command has a path"? [Consistency, Spec §Edge Cases, SC-001]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 measurable from automated evidence without human judgement? [Measurability, Spec §SC]
- [x] CHK013 - Is the baseline for each success criterion stated (2 of 14 panels, 1 duplicate access key, 1 shadowing key)? [Measurability, Spec §SC-001, SC-002]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are corrupt, unknown, reserved and conflicting stored entries each covered by a defined outcome? [Coverage, Spec §US3 scenario 4, Clarifications]
- [x] CHK015 - Is the behaviour of Space while typing in a text field covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the piano-roll keyboard gap explicitly excluded with its owning feature rather than silently omitted? [Coverage, Spec §Edge Cases, Non-goals]

## Non-Functional, Privacy and Invariants

- [x] CHK017 - Is it stated that bindings are user preferences and never song/workspace data, so no lock/revision path is involved? [Assumption, Spec §NFR-001, Clarifications]
- [x] CHK018 - Is "no network" stated for the map and dialog? [Completeness, Spec §NFR-001]
- [x] CHK019 - Is the Qt-free core boundary stated? [Consistency, Spec §NFR-002]
- [x] CHK020 - Are regression requirements for the MG-302 inventory and MG-309 capability map stated? [Coverage, Spec §NFR-003]

## Dependencies, Evidence and Human Control

- [x] CHK021 - Is the divergence from the MG-526 predecessor and the concurrent playback work recorded? [Dependency, Spec header]
- [x] CHK022 - Is it stated that conflicts are refused rather than silently resolved (user control)? [Clarity, Clarifications]
- [x] CHK023 - Is it stated that automated reachability evidence is not user research? [Assumption, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; keymap conflicts, focus regions and label naming policy cross-checked against the GUI tests after merging with MG-512..516.
