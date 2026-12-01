# Context Inspector Requirements Checklist: MG-398 Context inspector

**Purpose**: Unit tests for the requirements of the Studio 2.0 context inspector (shared selection, workspace-routed
edits, locks, regression, network, durability, control, privacy, keyboard, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.
Depth: standard; audience: lead reviewer at merge.

## Requirement Completeness

- [x] CHK001 - Are the properties shown for each selection kind (track, notes, range) enumerated? [Completeness, Spec §FR-002, contracts/inspector-contract.md]
- [x] CHK002 - Are all lock sources (track, note, chord, section, region locks) listed for display? [Completeness, Spec §FR-003]
- [x] CHK003 - Is every edit kind listed with its value range? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK004 - Is the dock identity, placement and View > Panels path specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is the precedence between notes, range and track selections defined unambiguously? [Clarity, Clarifications]
- [x] CHK006 - Is "one gesture = one version" made concrete (explicit Apply or Enter, no write while typing)? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 - Is the all-or-nothing rule for multi-note edits with partial locks stated? [Clarity, Edge Cases, data-model.md]

## Requirement Consistency

- [x] CHK008 - Are inspector refusals consistent with the workspace service's lock rules (lock changes by the person, locked material unchanged)? [Consistency, Spec §FR-005]
- [x] CHK009 - Are track rename/instrument rules consistent with the MG-438 track operations? [Consistency, contracts/inspector-contract.md]
- [x] CHK010 - Is the single-selection requirement consistent with the IA's "one selection visible in every view"? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK011 - Are the randomized oracle size (300 selections) and the per-edit version counts measurable? [Measurability, Spec §SC-001, SC-003]
- [x] CHK012 - Is "zero extra actions" for shared selection objectively verifiable? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are missing (deleted) selected notes covered? [Edge Case, Spec §FR-006]
- [x] CHK014 - Is the read-only workspace case specified (edits disabled with reason)? [Coverage, Edge Cases]
- [x] CHK015 - Is stale-base refusal (song changed between display and Apply) specified? [Coverage, Exception Flow, Gap]
- [x] CHK016 - Is the empty-song / nothing-selected state defined? [Edge Case, Spec §US1 scenario 3]

## Invariants, Network, Durability, Control, Privacy

- [x] CHK017 - Is it stated that the inspector owns no song data or selection and writes only through the document path? [Spec Data ownership, FR-001, FR-004]
- [x] CHK018 - Is it stated that the inspector never contacts a provider or network? [Gap]
- [x] CHK019 - Is undo of an inspector edit specified as one step? [Durability, Spec §US2]
- [x] CHK020 - Are lock/unlock commands reserved to the person (no agent path)? [Human control, Spec §FR-005]

## Accessibility and Keyboard

- [x] CHK021 - Are spoken names and keyboard reachability required for every inspector control? [Accessibility, Spec §FR-008]
- [x] CHK022 - Is lock state required as text, not colour alone? [Accessibility, Spec §FR-003]

## Evidence and Regression

- [x] CHK023 - Are the regression suites (layouts, track manager, region locks, keyboard map, focus, naming) listed? [Regression, plan]
- [x] CHK024 - Is the layout catalog change (22 panels) and its effect on saved layouts addressed? [Dependency, plan, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; honest save header, explicit-apply inspector, parity-tested dock consolidation, non-modal notifications and single-run command palette cross-checked against tests.
