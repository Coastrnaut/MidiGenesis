# Factory Requirements Quality Checklist: Song factory batch runner (MG-3656)

**Purpose**: Unit tests for the requirements of the batch runner (guards, no resend, records, joins, routes)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Are all fields of the factory arm and the pool, with allowed values, specified? [Completeness, Spec §FR-002]
- [x] CHK002 - Is what is written before the send and after it (and before display) specified? [Completeness, Spec §FR-005]
- [x] CHK003 - Are every pause and stop reason and its code enumerated? [Completeness, Spec §FR-008..010]
- [x] CHK004 - Is consent specified (what is shown, what is recorded, when it is required)? [Completeness, Spec §FR-014]

## Requirement Clarity

- [x] CHK005 - Is a "stale" reading defined in measurable terms (age, relation to the last send)? [Clarity, Spec §FR-009]
- [x] CHK006 - Is "spend refusal" defined (which route failures and reply texts count)? [Clarity, Spec §FR-010]
- [x] CHK007 - Are the three seam kinds and the undecidable seam defined? [Clarity, Spec §US4, §Clarifications]
- [x] CHK008 - Is "the same cell" defined (same request hash, brief, seed, arm label)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 - Is the factory arm label distinguished from MG-3651's experiment arm everywhere? [Consistency, Spec §Meaning]
- [x] CHK010 - Do exit codes agree with run states? [Consistency, Spec §FR-016]
- [x] CHK011 - Is concurrency (jobs) consistent with the per-send reading rule? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are interrupted sends (record with no outcome) covered? [Coverage, Spec §FR-006]
- [x] CHK013 - Are 429, empty replies and mixed pools or arms covered? [Edge Case, Spec §Edge Cases, §FR-010]
- [x] CHK014 - Is the behaviour of plan and dry run (no route, no program, no connection) stated? [Coverage, Spec §FR-012]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Are the no-silent-fallback, no-switch and no-resend rules stated as requirements? [Completeness, Spec §FR-006, §FR-010]
- [x] CHK016 - Is it stated where raw replies live and that only hashes leave the run folder? [Privacy, Spec §Assumptions]
- [x] CHK017 - Are the dependencies on MG-3653/3654/3655/3657/3662 named with the seam each leaves? [Dependency, Spec §Assumptions]
- [x] CHK018 - Is the host split (mock in midigenesis, cli in midigenesis_ws) stated, with the refusal for the wrong host? [Clarity, Spec §FR-013]
