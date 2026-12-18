# Diagnostics Honesty Checklist: Compiling over a song names every controller it leaves out

**Purpose**: Review the quality of the requirements for the new warning (text, completeness, determinism, no change of the song, guard rail)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all kinds of controller event (program change, controller, pitch bend, channel pressure, key pressure) listed as things that can be named? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is it specified which tracks are compared and which are not (locked, left out by the plan, no base)? [Completeness, Spec §FR-005]
- [ ] CHK003 - Is the advice of the warning (how to keep the events) specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the behaviour when the compile fails, or the lock check refuses afterwards, specified? [Coverage, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "dropped" defined exactly (same tick, kind, number and value; counted with multiplicity)? [Clarity, Spec §FR-004, data-model.md]
- [ ] CHK006 - Is "each one" defined at a fixed grain (per controller per track, with count and bars) rather than per event? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are bars counted from a stated origin (from 1) and from a stated time map? [Clarity, data-model.md]
- [ ] CHK008 - Is the exact message and hint wording fixed in a contract? [Clarity, contracts/compile-base-controllers.md]

## Requirement Consistency

- [ ] CHK009 - Is the decision to name rather than keep consistent with the MG-3558 advice text that a plan keeps no controllers but its PATCH ones? [Consistency, research.md]
- [ ] CHK010 - Do the spec's order rule (FR-008) and the contract's order agree? [Consistency, Spec §FR-008]
- [ ] CHK011 - Is the severity (warning, compile succeeds) the same in spec, contract and plan? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [ ] CHK012 - Can "no change of the compiled song" be measured objectively (equal song, equal MIDI bytes)? [Measurability, Spec §SC-003]
- [ ] CHK013 - Does each acceptance scenario name concrete inputs (tracks, controllers, bars) and expected text? [Measurability, Spec §User Story 1]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are the cases "event written again by the plan", "locked track" and "song without controllers" covered by scenarios? [Coverage, Spec §User Story 1]
- [ ] CHK015 - Are program-change-only tracks, key pressure and events in bars outside the plan's sections addressed? [Edge Case, Spec §Edge Cases]

## Dependencies, Assumptions and Guard Rail

- [ ] CHK016 - Is the assumption that no chart command compiles over a base recorded with how it was checked? [Assumption, research.md]
- [ ] CHK017 - Is it stated that chart MIDI bytes and Music-lane numbers do not move? [Assumption, Spec §Assumptions]
- [ ] CHK018 - Are the other doors (studio editor, MCP compile tool) that show the same warning named? [Dependency, Spec §User Story 2]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
