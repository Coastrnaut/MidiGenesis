# Review Checklist: `studio stats adjust` and `studio stats bootstrap` (MG-902)

**Purpose**: Requirements-quality review before implement: numeric parity, draw order, registry read-only, input
validation, catalog/envelope, condition 9 real captures, error handling
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item (not that code is done). Evaluated by the
slot-2 agent at the reviewer's request (autonomous run); items that failed were fixed in spec.md first.

## Numeric parity

- [x] CHK001 Is the oracle for every result field named (which stats.py function, with which arguments)? [Completeness, Spec FR-002, FR-003, FR-006]
- [x] CHK002 Is "equal" defined as exact (bit for bit, same JSON types) rather than within a tolerance? [Clarity, Spec FR-007, SC-002]
- [x] CHK003 Are the reference files to reproduce listed by method id? [Completeness, Spec FR-008]
- [x] CHK004 Are NaN, infinities and tuples mapped to JSON explicitly? [Clarity, Spec FR-006]
- [x] CHK005 Are p values outside [0, 1] specified (clamped as stats.py, not refused)? [Edge Case, Spec Edge Cases]
- [x] CHK006 Is tie handling (equal p keep input order) specified? [Edge Case, Spec Edge Cases]
- [x] CHK007 Does the parity requirement list the synthetic case classes beyond the reference files? [Coverage, Spec FR-010]

## Draw order

- [x] CHK008 Is the draw-order requirement stated for every resampling method (percentile, cluster, BCa, permutation)? [Completeness, Spec FR-009]
- [x] CHK009 Is the count (first 1,000 indices) and the fixture source (MG-721) quantified? [Measurability, Spec FR-009, SC-003]
- [x] CHK010 Is it stated that the existing pins stay unchanged when the BCa pin is added? [Consistency, Spec FR-009]
- [x] CHK011 Is the one-item draw rule (no random number taken) addressed? [Edge Case, Spec Edge Cases]

## Registry read-only

- [x] CHK012 Is read-only use stated as a byte-level requirement with the test that proves it? [Measurability, Spec FR-004, SC-004]
- [x] CHK013 Is it stated which registry the tests read (hand-built only, never the frozen one)? [Assumption, Spec Clarifications]
- [x] CHK014 Are not-run members (missing key or null) and extra keys outside any family specified? [Coverage, Spec US1, Edge Cases]

## Input validation

- [x] CHK015 Is the closed params set of each form and method listed with types and ranges? [Completeness, Spec FR-001, FR-005]
- [x] CHK016 Are booleans as p values and as values refused explicitly? [Clarity, Spec FR-011]
- [x] CHK017 Is every malformed-registry case enumerated? [Completeness, Spec FR-011]
- [x] CHK018 Is the method/value-shape pairing (percentile units, cluster clusters, bca either) specified? [Consistency, Spec FR-005, US4]
- [x] CHK019 Are unknown registry family keys and empty inner clusters specified? [Edge Case, Spec Edge Cases]

## Catalog and envelope

- [x] CHK020 Are catalog presence on both hosts, schemas, side effect, exit codes and executed examples required? [Completeness, Spec FR-012]
- [x] CHK021 Are the result schema names and top-level keys defined? [Clarity, Spec Key Entities]
- [x] CHK022 Is the overrides rule stated for both commands (bootstrap lists resamples/seed; adjust has none)? [Consistency, Spec FR-014]
- [x] CHK023 Are the regenerated artifacts (catalog docs, audit, client) named? [Completeness, Spec FR-012]

## Condition 9 real captures

- [x] CHK024 Does the spec require every result-schema key to appear in a real capture, with a failing key-presence pass otherwise? [Completeness, Spec FR-013]

## Error handling

- [x] CHK025 Are exit codes and diagnostic codes given for refusals, unreadable files and stats.py exceptions? [Completeness, Spec FR-011]
- [x] CHK026 Is it stated that no file is written on any path, including errors? [Coverage, Spec FR-004, US4]
- [x] CHK027 Is the performance target quantified with a load (resamples and units) and a time? [Measurability, Spec SC-005]

## Notes

- Fixed before ticking: CHK012 (named the test comparing registry bytes), CHK019 (unknown family keys, empty inner
  clusters), CHK021 (result schemas and keys added to Key Entities), CHK022 (adjust has no overrides).
