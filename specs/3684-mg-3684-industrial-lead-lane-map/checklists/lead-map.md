# Lead-map Requirements Quality Checklist: MG-3684

**Purpose**: Unit tests for the requirements of the industrial lead-lane map (data integrity, provenance and privacy,
the never-guess rule, the CLI contract, product and accept.py parity)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 Is every column of a map row (title, lane, source sha256, reason) defined with its allowed form? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 Are the exact titles recorded as unknown named, and is it stated that no lane is derived for them? [Completeness, Spec §FR-002]
- [x] CHK003 Is the content of the `lead_map` report section fully listed, including null values for unmapped titles? [Completeness, Spec §FR-005]
- [x] CHK004 Are all accept.py refusal reasons for lead `map` listed (unknown, absent, stale, funk, bad title)? [Completeness, Spec §FR-008, contracts/lead-map.md]

## Requirement Clarity

- [x] CHK005 Is "source" in the ledger acceptance given one meaning (sha256 of the title's O chart bytes)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "reported unscored" defined in observable terms (empty leads list, melody terms unknown)? [Clarity, Spec §FR-006]
- [x] CHK007 Is the reading of the coverage clause stated with the measurement that motivates it? [Clarity, Spec §Background, research.md R1]

## Requirement Consistency

- [x] CHK008 Do the spec, the data model and the contract use the same state words (mapped, unknown, absent)? [Consistency]
- [x] CHK009 Is the industrial-only rule the same for the product (usage error) and accept.py (error verdict)? [Consistency, Spec §US2, §Clarifications]
- [x] CHK010 Is it stated that the product and accept.py read the same bytes and how each proves it (manifest sha256)? [Consistency, Spec §FR-003, §FR-008]

## Acceptance Criteria Quality

- [x] CHK011 Are the success criteria countable (196 mapped, 4 unscored, 0 guessed, 200 of 200 agreeing)? [Measurability, Spec §SC-001..003]
- [x] CHK012 Is "unchanged without a title" measurable as byte equality? [Measurability, Spec §FR-007, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 Are the malformed-map cases (header, columns, title form, duplicate, empty lane, hash form) specified with one error code? [Coverage, Spec §FR-009]
- [x] CHK014 Is the case of a later step (chart differs from the pinned O) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is the case of a mapped lane with no sounding notes specified? [Edge Case, Spec §US1 scenario 3]
- [x] CHK016 Is the title-plus-lane conflict specified? [Edge Case, Spec §US2 scenario 4]

## Non-Functional: provenance and privacy

- [x] CHK017 Is it stated that only lane codes, reasons and hashes are committed, never chart text? [Privacy, Spec §FR-010]
- [x] CHK018 Is the private source table identified by its sha256 so the map's provenance can be checked? [Provenance, Spec §Background]
- [x] CHK019 Do tests rely only on synthetic charts? [Privacy, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK020 Is the boundary with MG-3683 (coverage) and MG-3688 (automatic selection) stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
