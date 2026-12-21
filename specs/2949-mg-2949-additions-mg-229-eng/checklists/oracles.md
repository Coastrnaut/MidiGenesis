# Oracle Requirements Quality Checklist: MG-2949

**Purpose**: Unit tests for the requirements of the canon coverage and oracles
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all nine forms of AC-1 mapped to exactly one catalogue id and one proving test? [Completeness, Spec §FR-001, contracts/coverage-table.md]
- [ ] CHK002 - Is the image of a leader note defined for each of the three older forms (time shift, pitch rule, duration)? [Completeness, Spec §FR-002..FR-004]
- [ ] CHK003 - Is the axis of the inversion canon defined without reference to the generator code? [Clarity, Spec §FR-003]
- [ ] CHK004 - Are the planted negatives named (which mutation, which other forms)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "nearest pitch of the key" defined including the tie between a lower and a higher key pitch? [Ambiguity, Spec §FR-003, research R3]
- [ ] CHK006 - Are "one bar" and "two beats" tied to the active metre of each context? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Is it stated which note properties take part in matching (velocity excluded)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the treatment of images that pass the span end consistent between FR-002, FR-003 and the edge cases? [Consistency]
- [ ] CHK009 - Do the contexts named in the clarifications match those in FR-005 and SC-002 (4 contexts, 5 seeds)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-002 and SC-003 countable (60 runs, each other form, 100% of mutations)? [Measurability]
- [ ] CHK011 - Is "no product change" verifiable as a file-set rule (only tests/ and the spec folder)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is the case of a leader whose image coincides with another leader note addressed (pairing order)? [Edge Case, Spec §Clarifications]
- [ ] CHK013 - Is a form failing to give notes on a context covered as a failure rather than a skip? [Coverage, Gap]

## Dependencies and Assumptions

- [ ] CHK014 - Is the reliance on MG-230's test for six forms stated, with that test left unchanged? [Dependency, Spec §FR-006]
- [ ] CHK015 - Are the baseline fingerprints named as unchanged and re-checked? [Assumption, Spec §FR-007]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
