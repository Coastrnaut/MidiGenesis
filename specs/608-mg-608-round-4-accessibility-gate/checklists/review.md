# Review Checklist: MG-608 Round 4 accessibility gate

**Purpose**: Unit tests for the MG-608 requirements (surface coverage, keyboard, names and descriptions, contrast,
focus order, owner checks pending, honest evidence, MG-541 regression)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.
`/speckit-implement` reads these markers but never changes them.

## Surface coverage

- [x] CHK001 - Are all 15 surfaces from the lead brief listed with how each is opened and in which state? [Completeness, Spec §FR-001, Plan §Surfaces]
- [x] CHK002 - Is the default focus control named for every dialog and window surface? [Clarity, Plan §Surfaces]
- [x] CHK003 - Are moved surfaces (Studio pages, Panels anchors, Settings window) distinguished from new ones where it matters? [Clarity, Spec §Context]

## Keyboard and focus order

- [x] CHK004 - Is "reachable" defined (visible, enabled, Tab-focusable controls of the surface)? [Clarity, Spec §US1]
- [x] CHK005 - Is the reading-order rule quantified (one-row tolerance, wrap allowed, dialogs only)? [Measurability, Spec §Clarifications]
- [x] CHK006 - Are states where controls are hidden by level or state excluded explicitly? [Edge Case, Spec §Edge Cases]

## Names and descriptions

- [x] CHK007 - Is the set of input controls that need a description enumerated? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are the naming rules referenced to the existing MG-529 rule list rather than redefined? [Consistency, Spec §US2]

## Contrast

- [x] CHK009 - Are the themes, the 4.5:1 text target and the exemption of disabled controls specified? [Completeness, Spec §US3, Edge Cases]
- [x] CHK010 - Is the limitation for style-sheet or custom-painted colours documented? [Assumption, Research]

## Owner checks and honesty

- [x] CHK011 - Are the owner checks (Narrator, high contrast, Axe.Windows/Accessibility Insights) required to be listed as pending? [Completeness, Spec §US4, SC-004]
- [x] CHK012 - Is it required that no human or screen-reader result is reported and automation is labelled? [Clarity, Spec §FR-006]
- [x] CHK013 - Is a checker required that rejects missing surfaces, non-pending owner rows and unsupported claims? [Coverage, Spec §FR-005]

## Regression and evidence

- [x] CHK014 - Is it required that MG-541 checks and recorded counts stay unchanged? [Consistency, Spec §FR-004, SC-003]
- [x] CHK015 - Is it required that every red-run finding is fixed in code and listed in the report? [Traceability, Spec §FR-003, SC-002]
- [x] CHK016 - Are evidence locations (red and green logs) and CTest names specified? [Completeness, Plan §Structure]
- [x] CHK017 - Is the provider-free opening of connection dialogs (mocks only) required? [Coverage, Spec §Assumptions]

## Notes

- Generated 2026-12-02 for the lead review; all items left unchecked.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-02: requirement present in spec.md and traced in tasks.md/tests
