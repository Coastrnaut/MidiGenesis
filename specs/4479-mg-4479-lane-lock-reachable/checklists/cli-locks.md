# Command-line lock reference Checklist: A lane can be locked by its name or id

**Purpose**: Requirements-quality review of how `studio lock` reads a track reference (number against name), its refusals, byte identity and plants
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/lock-track-ref.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the requirement-quality item met; it says nothing
about the code. The author ticks none of these (lead's instruction).

## Requirement Completeness

- [ ] CHK001 - Is it stated for each of `--track`, `--tracks` and `--notes` whether a name is accepted in stage 2, or only a whole id? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 - Is the behaviour of `studio lock remove` by name stated as fully as `lock add` (override, already unlocked, shared name)? [Completeness, Spec §FR-005, US2 AS4]
- [ ] CHK003 - Are the stage 1 and stage 2 outcomes for the same input (`2nd Guitar`) both specified, with which one is accepted at which point? [Completeness, Spec US1 AS1, US2 AS1, Clarifications]
- [ ] CHK004 - Is the answer text of a successful lock by name specified (label form, id shown when shared or empty)? [Completeness, Spec §FR-008, Contract §3]
- [ ] CHK005 - Is it stated that a refusal makes no new version and changes no lock flag, for every refusal kind? [Completeness, Spec §FR-002, §FR-003]

## Requirement Clarity

- [ ] CHK006 - Is "a whole id" defined by one named rule (MG-4870's reader), with its accepted forms listed or referenced? [Clarity, Spec Edge Cases, Clarifications]
- [ ] CHK007 - Is "exact name" defined well enough to decide case, inner blanks and blanks around the name? [Clarity, Spec §FR-003]
- [ ] CHK008 - Are the exit code and message code of every refusal named, not only described? [Clarity, Spec §FR-002, §FR-003, Contract]
- [ ] CHK009 - Is the length limit stated with its unit (characters or bytes) and with which options it applies to? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK010 - Do the digits-that-are-a-name rule (Edge Cases, US2 AS3) and the byte-identity rule (FR-007) agree for `808`? [Consistency]
- [ ] CHK011 - Do the contract's refusal sentences match the spec's FR-002/FR-003 wording (option, text as typed, "nothing was written")? [Consistency, Contract §2-3]
- [ ] CHK012 - Is the use of "track number" and "track id" consistent across Background, stories and FRs? [Consistency, Terminology]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-001's "100% of the tested texts" be judged from a list of texts named in the spec? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is "byte for byte as before" anchored to a named baseline (answer, exit code, stored song at which revision)? [Measurability, Spec §FR-007, US1 AS3]
- [ ] CHK015 - Does each planted fault name the test case that must fail and the failure it must show? [Measurability, Spec §FR-009, Plan Testing]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are an empty name, a blanks-only name and an over-long name each given an outcome? [Edge Case, Spec Edge Cases]
- [ ] CHK017 - Is a track whose id is 0 or shared covered, both by name and by `id:N`? [Edge Case, Spec Edge Cases]
- [ ] CHK018 - Is a name that looks like `id:N` but names a track (a track literally named `id:5`) given an outcome? [Gap]
- [ ] CHK019 - Is the stale-revision case for a lock by name stated as unchanged? [Coverage, Gap]

## Dependencies and Assumptions

- [ ] CHK020 - Is the dependency on MG-4870 joining first stated with what happens if it does not? [Dependency, Spec Assumptions]
- [ ] CHK021 - Is the MG-4418 "wire or remove" note assigned to someone who records it? [Dependency, Spec §FR-004]
- [ ] CHK022 - Is the owner-wording status of the new sentences a person sees stated? [Assumption, Spec Assumptions, Contract]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
