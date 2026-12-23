# Journey Requirements Quality Checklist: MG-2422

**Purpose**: Unit tests for the requirements of the offline keyboard and screen-reader journey (reachability, naming, announcements, failure on revert, offline and no consent, old route, GUI split boundary)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all journey steps listed in a fixed order, from start screen to MIDI export? [Completeness, Spec §FR-001]
- [x] CHK002 Does every step state its keyboard path, spoken name and announcement? [Completeness, Spec §FR-001..FR-003]
- [x] CHK003 Is the provider studio's keyboard way in named explicitly? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 Is "keyboard path" defined so a pointer path can be recognised without judgement? [Clarity, Spec §FR-002]
- [x] CHK005 Is the action bound quantified and the counting rule stated? [Clarity, Spec §FR-005, §Clarifications]
- [x] CHK006 Is "spoken name" defined without claiming real screen-reader listening? [Clarity, Spec §Assumptions]
- [x] CHK007 Are the "new song", "generate" and "export" steps tied to named commands? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do the step count (8) and the action bound (16) agree between spec, success criteria and plan? [Consistency, Spec §SC-001, §SC-002]
- [x] CHK009 Are the failure codes the same in the spec and the contract? [Consistency, contracts/offline-journey.md]

## Acceptance Criteria Quality

- [x] CHK010 Is the AC-1 failure condition (MG-292 reverted) reproducible by a stated planted input? [Measurability, Spec §FR-008, §Clarifications]
- [x] CHK011 Are SC-001..SC-004 each countable? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK012 Are both the primary journey and the broken-journey cases specified? [Coverage, Spec §US1, §US2]
- [x] CHK013 Is the start screen switched off ("don't show again") covered as an alternate start? [Coverage, Spec §Edge Cases, §FR-009]

## Edge Case Coverage

- [x] CHK014 Are a stored Mock mode, a missing preference and a step with two keyboard paths addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 Is it required that the journey contacts nothing and shows no consent prompt? [Privacy, Spec §FR-007]
- [x] CHK016 Is it required that announcements are text, not colour or sound only, and carry no song content, paths or provider text? [Accessibility/Privacy, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK017 Is the single source of keyboard paths (the command and key catalogue) stated? [Dependency, Spec §Assumptions]
- [x] CHK018 Is the boundary between this feature and the GUI window-walk split stated, including who wires a missing window path? [Scope, Spec §Assumptions]
