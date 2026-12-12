# Experiment Arm Requirements Checklist: Album shared-bible arm

**Purpose**: Requirements-quality review of the arm comparison (B vs C), its evidence and its limits
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.
Reviewed autonomously by the group G-D agent (lead decision under the owner's standing rule).

## Requirement Completeness

- [x] CHK001 - Is what "passing the bible" means defined for both the request and the realisation? [Completeness, Spec §Clarifications, §FR-001, §FR-003]
- [x] CHK002 - Is the no-bible arm's behaviour stated as explicitly as the shared-bible arm's? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the per-song record fields listed? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the bible id derivation stated so it is reproducible? [Clarity, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is the key-moving rule exact, including ties? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the tempo rule exact (clamp to band edges)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the planted brief fully specified (keys, tempos, bible) with the expected moves worked out? [Clarity, Spec §Clarifications]

## Consistency and Validity of the Comparison

- [x] CHK008 - Is the seed held equal across arms so the bible is the only difference? [Consistency, Spec §FR-006]
- [x] CHK009 - Is a negative control defined (a bible that changes nothing gives equal hashes)? [Coverage, Spec §SC-003]
- [x] CHK010 - Is "passed only to the first song" excluded by a per-song requirement? [Coverage, Spec §FR-001, §SC-002]

## Acceptance Criteria Quality

- [x] CHK011 - Do AC-1 and AC-2 map to counted success criteria? [Measurability, Spec §SC-001, §SC-002]

## Exception Flows

- [x] CHK012 - Are provider failure, MGL errors and an empty song list given stated outcomes? [Coverage, Spec §Edge Cases, §FR-007]
- [x] CHK013 - Is a plan without a KEY statement addressed? [Edge Case, Spec §Edge Cases]

## Integrity, Scope and Assumptions

- [x] CHK014 - Is the mock-only, no-network, 0 USD constraint stated? [Constraint, Spec §FR-008]
- [x] CHK015 - Are the planted plans stated to be written for the test (no copied music)? [Constraint, Spec §Clarifications]
- [x] CHK016 - Is it stated that historical E31 records and scripts stay unchanged, and which command runs the arm? [Scope, Spec §Assumptions]
- [x] CHK017 - Are motif and palette application recorded as out of scope rather than silently missing? [Scope, Spec §Clarifications, §Assumptions]

## Notes

- One fix during review: CHK007 found the planted-brief expectation ambiguous ("A minor or C major"); the spec now works
  out the tie rule and names C major for both songs.
