# Text Size Requirements Checklist: MG-535 Resizable text

**Purpose**: Reviewer-owned unit tests for the MG-535 requirements (legible prompt, notices and save status at large text)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. Items are left unchecked for the lead.

## Completeness

- [x] CHK001 - Are all three acceptance texts (prompt, notices, save status) named with a legibility rule each? [Completeness, Spec §FR-004..FR-006]
- [x] CHK002 - Is the range of supported sizes (100..225 %) and the menu's fixed steps stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the storage location, timing and scope (per user, never song data) of the preference specified? [Completeness, Spec §FR-003]
- [x] CHK004 - Are documentation updates (keyboard reference, capability map) required for the new menu entries? [Spec §NFR-002]

## Clarity

- [x] CHK005 - Is "legible" defined measurably (no clipped text, at least 3 prompt lines, full save status)? [Clarity, Spec §SC-001, SC-002]
- [x] CHK006 - Is "notice" defined (status bar message) and the treatment of notices longer than the bar explicit? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the default (follow Windows) and its fallback when Windows has no value stated? [Clarity, Spec §Edge Cases]

## Consistency

- [x] CHK008 - Do the new menu entries avoid conflicts with the keyboard map (access keys unique, no new shortcuts that shadow the roll's Ctrl+= zoom)? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is the boundary with MG-534 (DPI) consistent across spec and plan (no scale-factor changes)? [Consistency, Spec §Dependency, Plan §Coordination]

## Coverage and Edge Cases

- [x] CHK010 - Are out-of-range stored values, missing system values and explicit-font widgets addressed? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the behaviour when Windows text size changes while the studio runs defined? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Are fixed-height text views outside the acceptance set explicitly classified (scroll, not clipped)? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies, Evidence

- [x] CHK013 - Is it stated that the system value is only read and no network is used? [Spec §NFR-001, Assumptions]
- [x] CHK014 - Is the evidence limited to font-metric checks, with a person's review deferred to MG-540? [Assumption, Spec §Non-goals]
- [x] CHK015 - Are regression suites (keyboard map, naming scan, studio tests) named as must-stay-green? [Spec §NFR-002]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; ID-keyed accessible note list, system text scale and motion follow, de-duplicated accessible alerts and live keyboard reference cross-checked against tests.
