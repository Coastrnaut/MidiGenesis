# Spend-Safety Requirements Checklist: FS-A fullsong safe spend path

**Purpose**: Unit tests for the requirements text of MG-1127 (no-send guarantees, cap refusal ordering, no resend,
strict options, defaults identity, records)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the code is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are the no-send guarantees of the mock path stated for every counter the spy reports (transport attempts, host lookups, network objects)? [Completeness, Spec §US1, §SC-001]
- [ ] CHK002 - Is every mock script's behaviour defined for both variants, including what P does under a T-only script? [Completeness, Spec §FR-001, data-model]
- [ ] CHK003 - Are all start-time refusals (missing song cap, song cap over room, conflicting provider/variant, Claude mock without ring ledger) listed with their exit codes? [Completeness, Spec §FR-002, §FR-004]
- [ ] CHK004 - Is the wire log content of a song-cap or credit-gate refusal specified (a refused line, as for the share cap)? [Gap, Spec §FR-004, §FR-005]
- [ ] CHK005 - Are the new `result.json` fields named with their types and their value when not applicable? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK006 - Is "charged" for the song cap defined (this process only, replayed answers free)? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK007 - Is the position of the song-cap and credit-gate checks among the existing wire checks stated, so a refused request is known to reserve nothing? [Clarity, Gap, Spec §FR-004]
- [ ] CHK008 - Is the dry-run first-input rule defined precisely enough to compute by hand (which texts, which tools, which margin)? [Clarity, Spec §FR-003, §US2]
- [ ] CHK009 - Are the option ranges stated as closed integer ranges with units? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK010 - Is the credit gate value consistent across clarifications, FR-005, contracts and research (800.000000 USD, fixed)? [Consistency]
- [ ] CHK011 - Are the song-cap refusal exit codes consistent between the user story (exit 3), the contract and FR-004? [Consistency, Spec §US3, contracts]
- [ ] CHK012 - Does the requirement that bench, aisong and production stay unchanged agree with every place the wire guard is modified? [Consistency, plan Constraints, Spec §Assumptions]

## Scenario and Edge Coverage

- [ ] CHK013 - Is the uncertain (no resend) scenario covered for both variants and is the replay of earlier answers specified? [Coverage, Spec §US5, §FR-007]
- [ ] CHK014 - Is the stop reason defined when more than one limit could refuse the same request? [Edge Case, Gap]
- [ ] CHK015 - Are the GEN route (MG-1145..1147) interactions with the song cap and credit gate addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK016 - Are the recorded command-line values that strictness must keep accepting enumerated? [Coverage, Spec §US4]

## Acceptance Criteria Quality

- [ ] CHK017 - Is the defaults-identity proof defined with a concrete, reproducible golden (what is hashed, on which runs, captured when)? [Measurability, Spec §FR-008, research R7]
- [ ] CHK018 - Does each user story name the test that proves it? [Traceability, Spec §US1-§US5]

## Dependencies and Assumptions

- [ ] CHK019 - Are the parts deferred to MG-1133 and MG-1134 (tool-turn option, brief, checkpoint settings line, kept .mid) named so this feature does not claim them? [Assumption, Spec §Assumptions]
- [ ] CHK020 - Are the prohibited test inputs (key files, paid sends, frozen folders) stated? [Completeness, Spec §FR-010]

## Notes

- Items are evaluated by the feature agent before `/speckit-analyze` (CLAUDE.md lesson 2026-12-03).
