# Text Size Requirements Checklist: MG-535 Resizable text

**Purpose**: Reviewer-owned unit tests for the MG-535 requirements (legible prompt, notices and save status at large text)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. Items are left unchecked for the lead.

## Completeness

- [ ] CHK001 - Are all three acceptance texts (prompt, notices, save status) named with a legibility rule each? [Completeness, Spec §FR-004..FR-006]
- [ ] CHK002 - Is the range of supported sizes (100..225 %) and the menu's fixed steps stated? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the storage location, timing and scope (per user, never song data) of the preference specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are documentation updates (keyboard reference, capability map) required for the new menu entries? [Spec §NFR-002]

## Clarity

- [ ] CHK005 - Is "legible" defined measurably (no clipped text, at least 3 prompt lines, full save status)? [Clarity, Spec §SC-001, SC-002]
- [ ] CHK006 - Is "notice" defined (status bar message) and the treatment of notices longer than the bar explicit? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the default (follow Windows) and its fallback when Windows has no value stated? [Clarity, Spec §Edge Cases]

## Consistency

- [ ] CHK008 - Do the new menu entries avoid conflicts with the keyboard map (access keys unique, no new shortcuts that shadow the roll's Ctrl+= zoom)? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Is the boundary with MG-534 (DPI) consistent across spec and plan (no scale-factor changes)? [Consistency, Spec §Dependency, Plan §Coordination]

## Coverage and Edge Cases

- [ ] CHK010 - Are out-of-range stored values, missing system values and explicit-font widgets addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is the behaviour when Windows text size changes while the studio runs defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Are fixed-height text views outside the acceptance set explicitly classified (scroll, not clipped)? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies, Evidence

- [ ] CHK013 - Is it stated that the system value is only read and no network is used? [Spec §NFR-001, Assumptions]
- [ ] CHK014 - Is the evidence limited to font-metric checks, with a person's review deferred to MG-540? [Assumption, Spec §Non-goals]
- [ ] CHK015 - Are regression suites (keyboard map, naming scan, studio tests) named as must-stay-green? [Spec §NFR-002]
