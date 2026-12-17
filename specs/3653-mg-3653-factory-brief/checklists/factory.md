# Factory brief and pool requirements checklist: MG-3653

**Purpose**: requirement quality for brief fields and ranges, derivation and determinism, pool uniqueness and check codes, refusals and exit codes, and no copied content.
**Created**: 2026-12-17

`[x]` means the reviewer found the requirement criterion met. It does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 Are all thirteen content fields of a brief, plus profile, number, seed, derived and sha256, listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is a range or allowed set defined for every content field? [Completeness, Spec §FR-002]
- [x] CHK003 Is the fill order of derived fields stated, including which fields depend on earlier ones? [Completeness, Spec §FR-004]
- [x] CHK004 Is a command-line form defined for every field that a request may give? [Completeness, Spec §FR-013]
- [x] CHK005 Are the pool's own fields (schema, profile, seed, count, briefs, sha256) listed? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Is "derived" defined as exactly the fields the request did not give? [Clarity, Spec §FR-003, SC-001]
- [x] CHK007 Is "near-duplicate pocket" defined with a measurable rule (hit set, rotation, one-hit tolerance, minimum hits)? [Clarity, Spec §FR-009]
- [x] CHK008 Is the hashed text defined (canonical JSON without the sha256 field) for both brief and pool? [Clarity, Spec §FR-006, FR-007]
- [x] CHK009 Is the seed's range and the per-brief seed of a pool defined? [Clarity, Spec §Clarifications]
- [x] CHK010 Is the hook note notation defined (scientific pitch, C4 = 60)? [Clarity, Spec §Clarifications]
- [x] CHK011 Is the grid step count per metre stated as a formula? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK012 Do the swing rules agree between FR-002 and the edge cases (50 forced for 6/8 and 12/8)? [Consistency]
- [x] CHK013 Do the check codes in FR-008 match the acceptance scenarios of User Story 2? [Consistency]
- [x] CHK014 Do the exit codes agree between FR-010, the edge cases and the CLI contract? [Consistency]
- [x] CHK015 Is the lead-lane rule (pitched lanes only) consistent with the front-lane rule (drums allowed)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK016 Is byte identity for the same request and seed measurable for both briefs and pools? [Measurability, Spec §SC-002]
- [x] CHK017 Is every planted fault kind named so that its refusal can be checked? [Measurability, Spec §SC-003]
- [x] CHK018 Is a performance bound stated with a number? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK019 Are refusals defined for given values out of range, with the field named and nothing written? [Coverage, Spec §US1-4, FR-003]
- [x] CHK020 Is behaviour defined when pool generation cannot find unique titles or pockets? [Edge Case, Spec §FR-007]
- [x] CHK021 Are existing output files covered for both brief and pool? [Edge Case, Spec §FR-007, FR-012]
- [x] CHK022 Are oversize, unreadable and non-JSON pool files covered? [Edge Case, Spec §Edge Cases]
- [x] CHK023 Are count bounds (0, above 1000) and an unknown profile covered? [Edge Case]

## Non-Functional and Dependencies

- [x] CHK024 Is the no-copied-content rule stated (word lists and templates written for the product, no artist names)? [Spec §FR-005]
- [x] CHK025 Is offline operation (no model, no network, no Python) and the Qt-free core stated? [Spec §FR-010, FR-011]
- [x] CHK026 Are the dependencies on the MG-3602 profiles and their lane and mode lists documented? [Assumption, Spec §Assumptions]
- [x] CHK027 Is portability of the generator across platforms required? [Spec §FR-004]

## Parity additions (owner decision 200)

- [x] CHK028 Is the import format defined (13 named columns, header, lane numbering, swing source, hook and form as text) with its refusal code and line naming? [Completeness, Spec §FR-014]
- [x] CHK029 Are the relaxed rules for imported briefs stated explicitly, so check-pool results on imported pools are unambiguous? [Clarity, Spec §FR-014]
- [x] CHK030 Is the name guard list versioned, its matching rule (whole word or phrase, case-insensitive) and fields defined, with distinct codes for build and check? [Clarity, Spec §FR-015]
