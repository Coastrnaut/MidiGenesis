# Provider Safety, Record and Keyboard Checklist: Stop button for a provider batch (MG-3847)

**Purpose**: Requirements-quality review of no-resend/provider safety, record compatibility and keyboard/accessibility requirements
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is done.

## No-resend and provider safety

- [x] CHK001 - Is "never resends" stated as a measurable rule (number of submissions after Stop)? [Measurability, Spec §FR-002, §SC-001]
- [x] CHK002 - Is the number of cancel requests per open batch specified? [Clarity, Spec §FR-002]
- [x] CHK003 - Is the behaviour defined when the provider address changed since the batch was sent? [Edge Case, Spec §Edge Cases]
- [x] CHK004 - Is the behaviour defined when the cancel request cannot reach the provider? [Exception Flow, Spec §Edge Cases]
- [x] CHK005 - Is Stop's enabled state defined, including while another provider call runs? [Completeness, Spec §FR-001]
- [x] CHK006 - Is it stated that only the stand-in server is used in tests and no real provider? [Assumption, Spec §Assumptions]
- [x] CHK007 - Is the planted resend defined concretely enough to be built? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are booking rules for answered and cancelled requests specified? [Completeness, Spec §FR-007]

## Record compatibility

- [x] CHK009 - Are the outcome values and the rule for each named exactly? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK010 - Is it specified when the outcome is written and that finished records stay byte-identical? [Consistency, Spec §FR-005, §SC-002]
- [x] CHK011 - Is the reading rule for records without the outcome, and for an unknown value, defined? [Edge Case, Spec §FR-005]
- [x] CHK012 - Is the record state after Stop specified? [Completeness, Spec §FR-003]

## Keyboard and accessibility

- [x] CHK013 - Are the shortcut, its scope and its non-clash with menu access keys specified? [Completeness, Spec §US2, §FR-006]
- [x] CHK014 - Are the accessible name and description given as exact text? [Clarity, Spec §FR-006]
- [x] CHK015 - Is Stop's place in the tab order specified? [Coverage, Spec §US2]
- [x] CHK016 - Is the shortcut's behaviour with no open batch defined? [Edge Case, Spec §US2 scenario 2]
- [x] CHK017 - Is the window note after Stop specified so a screen reader user learns the outcome? [Completeness, Spec §FR-004]

## Notes

- `/speckit-implement` reads these markers and never changes them.
