# Journey Requirements Quality Checklist: MG-2422

**Purpose**: Unit tests for the requirements of the offline keyboard and screen-reader journey (reachability, naming, announcements, failure on revert, offline and no consent, old route, GUI split boundary)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all journey steps listed in a fixed order, from start screen to MIDI export? [Completeness, Spec §FR-001] (reader ae11, 2026-12-23: right)
- [x] CHK002 Does every step state its keyboard path, spoken name and announcement? [Completeness, Spec §FR-001..FR-003] (reader ae11, 2026-12-23: right)
- [x] CHK003 Is the provider studio's keyboard way in named explicitly? [Completeness, Spec §FR-006] (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK004 Is "keyboard path" defined so a pointer path can be recognised without judgement? [Clarity, Spec §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK005 Is the action bound quantified and the counting rule stated? [Clarity, Spec §FR-005, §Clarifications] (reader ae11, 2026-12-23: right)
- [x] CHK006 Is "spoken name" defined without claiming real screen-reader listening? [Clarity, Spec §Assumptions] (reader ae11, 2026-12-23: right)
- [x] CHK007 Are the "new song", "generate" and "export" steps tied to named commands? [Clarity, Spec §Clarifications] (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK008 Do the step count (8) and the action bound (16) agree between spec, success criteria and plan? [Consistency, Spec §SC-001, §SC-002] (reader ae11, 2026-12-23: right)
- [x] CHK009 Are the failure codes the same in the spec and the contract? [Consistency, contracts/offline-journey.md] (reader ae11, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK010 Is the AC-1 failure condition (MG-292 reverted) reproducible by a stated planted input? [Measurability, Spec §FR-008, §Clarifications] (reader ae11, 2026-12-23: right)
- [x] CHK011 Are SC-001..SC-004 each countable? [Measurability, Spec §SC] (reader ae11, 2026-12-23: right)

## Scenario Coverage

- [x] CHK012 Are both the primary journey and the broken-journey cases specified? [Coverage, Spec §US1, §US2] (reader ae11, 2026-12-23: right)
- [x] CHK013 Is the start screen switched off ("don't show again") covered as an alternate start? [Coverage, Spec §Edge Cases, §FR-009] (reader ae11, 2026-12-23: right)

## Edge Case Coverage

- [x] CHK014 Are a stored Mock mode, a missing preference and a step with two keyboard paths addressed? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23: right)

## Non-Functional Requirements

- [x] CHK015 Is it required that the journey contacts nothing and shows no consent prompt? [Privacy, Spec §FR-007] (reader ae11, 2026-12-23: right)
- [x] CHK016 Is it required that announcements are text, not colour or sound only, and carry no song content, paths or provider text? [Accessibility/Privacy, Spec §Edge Cases] (reader ae11, 2026-12-23: right)

## Dependencies & Assumptions

- [x] CHK017 Is the single source of keyboard paths (the command and key catalogue) stated? [Dependency, Spec §Assumptions] (reader ae11, 2026-12-23: right)
- [x] CHK018 Is the boundary between this feature and the GUI window-walk split stated, including who wires a missing window path? [Scope, Spec §Assumptions] (reader ae11, 2026-12-23: right)

## Review notes (2026-12-22, slot 2, per item, before implement)

- CHK001: FR-001 (8 steps in order, start screen to MIDI export).
- CHK002: FR-001..FR-003 (path, spoken name, announcement per step).
- CHK003: FR-006 (command palette route) and Assumptions.
- CHK004: FR-002 (the words click, drag, hover, mouse or "none" mark a pointer path).
- CHK005: FR-005 and Clarifications Q2 (16 actions; counting rule).
- CHK006: Assumptions (accessible name and description; no listening claimed).
- CHK007: Clarifications Q1 and Q3 (actionNewSong, its finish, actionExportProductionMidi).
- CHK008: SC-001 (8/8) and SC-002 (16) agree with FR-001, FR-005 and the plan.
- CHK009: the contract and the spec name the same six `journey.*` codes.
- CHK010: Clarifications Q4 (planted MG-292-era catalogue text, `journey.no_keyboard_path`).
- CHK011: SC-001..SC-004 are counts (8/8, 16, 4/4, fails).
- CHK012: US1 and US2.
- CHK013: Edge Cases and FR-009.
- CHK014: Edge Cases (Mock announced and not offline; missing preference Offline; two paths, shortest recorded).
- CHK015: FR-007; SC-002 now says what the table check measures and that live contacts and prompts are counted by the
  GUI split's window walk (fixed in this review).
- CHK016: Edge Cases (text, not colour or sound; no song content, paths or provider text).
- CHK017: Assumptions (the IA catalogue is the single source).
- CHK018: Assumptions (window walk is the GUI split; the split adds a missing palette route).
