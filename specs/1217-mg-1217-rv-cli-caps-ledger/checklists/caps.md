# Caps and Ledger Requirements Checklist: real_validation CLI caps and usage ledger (MG-1217)

**Purpose**: requirements quality for the usage stop, caps and the CLI usage ledger
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

`[x]` = reviewer judged the requirement text adequate (reviewed by the feature agent, autonomous run).

## Usage stop rules

- [x] CHK001 Are both stop thresholds (start + 5 points, 85%) stated with their comparison (at least)? [Clarity, Spec §FR-002, §FR-003]
- [x] CHK002 Is the source and format of the weekly reading defined, including who writes it? [Completeness, Spec §Clarifications, §Key Entities]
- [x] CHK003 Is it defined when the reading is checked (before start and before every cell)? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK004 Is the outcome of a stop (no process, halt reason, wire event, exit code) defined? [Completeness, Spec §FR-003, §Clarifications]

## Fail-closed

- [x] CHK005 Are missing, unreadable and out-of-range readings defined as stops? [Exception Flow, Spec §FR-003, §Edge Cases]
- [x] CHK006 Is it stated that a stop never resends or switches backend? [Consistency with owner Q4, Spec §Edge Cases]

## Ledger separation

- [x] CHK007 Is the CLI usage row's schema and label fully listed? [Completeness, Spec §FR-007]
- [x] CHK008 Is it stated that no spend file, key-ring ledger or share file is written, with a measurable check? [Measurability, Spec §FR-008, §SC-002]
- [x] CHK009 Is the estimate's price basis named and stated as never booked or enforced? [Clarity, Spec §Clarifications, §Assumptions]

## Caps

- [x] CHK010 Are turn, time and output caps each defined with range and default? [Completeness, Spec §FR-004, §FR-005, §Clarifications]
- [x] CHK011 Are option scope rules (CLI only, both-or-neither, required on real runs) defined? [Consistency, Spec §FR-001]

## Records

- [x] CHK012 Are caps recorded on every CLI cell and shown in the dry plan? [Coverage, Spec §FR-006, §FR-009]
