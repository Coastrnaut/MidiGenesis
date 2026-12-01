# Accessibility Requirements Checklist: MG-530 Custom piano accessibility

**Purpose**: Reviewer-owned unit tests for the requirements of MG-530 (note identity, position and pitch for assistive technology; keyboard editing)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/roll-accessibility.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
Generated items are left unchecked for the lead. Depth: standard; audience: reviewer.

## Requirement Completeness

- [ ] CHK001 - Are all facts each note item must state (pitch name and number, bar and beat, length, velocity, track, states) enumerated? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are all seven note operations that need a keyboard path listed, with the key for each documented or referenced? [Completeness, Spec §FR-007]
- [ ] CHK003 - Are the events raised for cursor moves, selection changes, applied edits and scene changes all specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the content of the roll's summary value fully specified, including the capped case? [Completeness, Spec §FR-004, Contract]
- [ ] CHK005 - Are documentation updates (keyboard reference, capability map, UX inventory) required explicitly? [Gap, Plan §Summary 4]

## Requirement Clarity

- [ ] CHK006 - Is "in view" defined precisely (drawn rectangle intersects the view; hidden layers excluded)? [Clarity, Spec §FR-001]
- [ ] CHK007 - Is the item order defined without ties (start, pitch descending, track, note ID)? [Clarity, Spec §FR-001]
- [ ] CHK008 - Is the length wording defined for whole, fractional and mixed beat values and for meter changes? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is "context" defined in terms of the edit scope, consistently with MG-413/MG-414? [Clarity, Spec §US1]
- [ ] CHK010 - Is the behaviour of Alt+Up/Down defined for focus mode and multi-track mode, including wrapping and skipping hidden or non-editable tracks? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK011 - Do the note-item wording rules agree with the MG-529 naming policy (names at least 2 characters, no role word at the end)? [Consistency]
- [ ] CHK012 - Does replacing Alt+Up/Down's previous pitch-nudge fall-through conflict with any documented MG-413..421 binding? [Consistency, Spec §Clarifications]
- [ ] CHK013 - Are the states in the contract (selectable, readOnly, offscreen) consistent with the spec's state words? [Consistency, Contract, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK014 - Is the oracle for item names independent of the wording function under test? [Measurability, Spec §SC-002, Plan §Test design]
- [ ] CHK015 - Can "keyboard focus changes 0 times" and "exactly 1 focus event per step" be measured objectively? [Measurability, Spec §SC-004]
- [ ] CHK016 - Is "0 pointer events" in the keyboard script measurable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK017 - Are empty song, empty view, dense view (cap), overlapping notes and hidden tracks addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK018 - Is the behaviour defined when the cursor note is outside the view or beyond the cap? [Coverage, Spec §US2, §FR-001]
- [ ] CHK019 - Are refused edits (locked note, context track, no scope) required to produce text reasons? [Coverage, Exception Flow, Spec §US3]
- [ ] CHK020 - Is item invalidation defined for deleted, moved-to-another-track and scrolled-away notes, with no re-binding? [Coverage, Spec §FR-008]

## Non-Functional and Invariants

- [ ] CHK021 - Is it stated that exposing items never edits the song, selection, viewport or workspace (lock/revision invariants untouched)? [Spec §FR-009]
- [ ] CHK022 - Is the work bound (view query plus cap; no per-note widget) stated measurably? [Spec §NFR-001]
- [ ] CHK023 - Are network-free and Qt-free core constraints stated? [Spec §NFR-002]
- [ ] CHK024 - Is it stated that no private data beyond track names and note facts is exposed, and nothing is logged or persisted? [Gap, Privacy]

## Dependencies, Assumptions and Evidence

- [ ] CHK025 - Is the dependency on MG-426 drum naming optional and its absent case defined? [Dependency, Spec §Clarifications]
- [ ] CHK026 - Is the assumption that Qt maps the interfaces to UI Automation labelled as unverified by a screen reader, with MG-540 owning the manual check? [Assumption, Spec §Assumptions]
- [ ] CHK027 - Are prior regression suites (layered-roll tests, MG-529 naming scan) named as must-stay-green? [Spec §NFR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
