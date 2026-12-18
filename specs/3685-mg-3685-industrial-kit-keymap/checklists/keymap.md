# Keymap Requirements Quality Checklist: MG-3685

**Purpose**: Unit tests for the requirements of the industrial kit keymap (lane provenance, the unmapped-never-cleared
rule, the CLI contract, product and oracle parity, privacy)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 Is every mapped lane tied to a named measurement record with its sha256? [Completeness, Spec §Background, §FR-002]
- [x] CHK002 Are the unmapped lanes listed by number with the reason they are unmapped? [Completeness, Spec §FR-003]
- [x] CHK003 Is the kit the map describes identified by version and variant hash? [Completeness, Spec §Background]
- [x] CHK004 Are all three consumers named (silent_140, lengths_141, the product sound check)? [Completeness, Spec §FR-006, §FR-007]

## Requirement Clarity

- [x] CHK005 Is the rule for lanes 17/18 stated with exact trigger bounds? [Clarity, Spec §Edge Cases]
- [x] CHK006 Is "selected per profile" given a concrete profile name and its refusal for unknown names? [Clarity, Spec §FR-005]
- [x] CHK007 Is "unknown" distinguished from "silent" for unprobed keys and unmapped lanes? [Clarity, Spec §US1, §Edge Cases]

## Requirement Consistency

- [x] CHK008 Do the lane counts agree across Background, FR-001 and SC-001 (18 mapped, 8 unmapped)? [Consistency]
- [x] CHK009 Are the product and accept.py exclusivity rules (profile vs file) the same? [Consistency, Spec §US1-4, §US3-3]
- [x] CHK010 Does the contract's `keymap_profile` result field appear in the requirements? [Consistency, Spec §FR-006, contracts/keymap-profile.md]

## Acceptance Criteria Quality

- [x] CHK011 Are parity and never-cleared outcomes stated as countable results (100% fields, 0 cleared)? [Measurability, Spec §SC-002, §SC-003]
- [x] CHK012 Is the hash equality between product and oracle stated as a criterion? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK013 Are silent, unknown, pass and refused outcomes each given a scenario? [Coverage, Spec §US1]
- [x] CHK014 Is the stale-file case for accept.py specified? [Coverage, Spec §US3-2]
- [x] CHK015 Is a track name outside the kit's lane names covered? [Edge Case, Spec §Edge Cases]

## Privacy and provenance

- [x] CHK016 Is it stated that only derived ranges, shifts and hashes are committed? [Privacy, Spec §FR-009]
- [x] CHK017 Is the difference between the recorded full.py hash and the album-1 note's earlier hash explained? [Provenance, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK018 Is the boundary with MG-3688 (automatic and factory selection) stated? [Dependency, Spec §Assumptions, §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
