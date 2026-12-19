# Requirements Quality Checklist: Harmonicity dial (MG-1477)

**Purpose**: Unit tests for the requirements of the harmonicity dial (range/default, direction measure, default identity,
scope)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the dial's engine, name, range, default and opt-in status all specified? [Completeness, Spec §FR-001]
- [ ] CHK002 Is what the dial changes (chord-tone weight) and what it leaves alone (rhythm, duration, velocity) stated? [Completeness, Spec §FR-002, Edge Cases]

## Requirement Clarity

- [ ] CHK003 Is "same direction" made precise for a seeded random choice (per seed and pooled)? [Clarity, Spec §FR-003]
- [ ] CHK004 Is the measuring fixture (key, progression, bars, seeds, register) named? [Clarity, Spec §US1]

## Requirement Consistency

- [ ] CHK005 Do the clarifications (range 1..16, default 4) agree with FR-001, the contract and the data model? [Consistency]
- [ ] CHK006 Is the spec consistent with the existing catalog fixtures that list the parameter? [Consistency, plan]

## Acceptance Criteria Quality

- [ ] CHK007 Are SC-001..SC-003 measurable without interpretation? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are out-of-range values, no chord, and no scale pitch in register covered? [Coverage, Edge Cases]
- [ ] CHK009 Is the MGL usage (PARAM on a track) covered? [Coverage, Spec §US2]

## Non-Functional and Constraints

- [ ] CHK010 Are "metric definition unchanged", CHART untouched and Qt-free stated? [Spec §FR-005]
- [ ] CHK011 Is the provenance of the earlier code (written without a spec, never run) recorded? [Traceability, Spec header]
