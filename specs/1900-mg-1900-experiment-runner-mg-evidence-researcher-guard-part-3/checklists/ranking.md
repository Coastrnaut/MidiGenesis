# Requirements review checklist: ranking rule, profiles, refusals and testability (MG-1900)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-19

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement completeness

- [x] CHK001 - Are both input files given a named schema with every field and its allowed values? [Completeness, Spec §FR-001, Data model]
- [x] CHK003 - Are the outputs (standing, rank, winner, tie group, plain composite, coverage, flag) all named? [Completeness, Spec §FR-004, §FR-005]

## Requirement clarity

- [x] CHK002 - Is the win rule written as an exact formula with every symbol (W+, W-, w*) defined? [Clarity, Spec §FR-003]
- [x] CHK004 - Is the per-term comparison tied to the composite's own fit, and is the equality tolerance stated? [Clarity, Spec §FR-002]
- [x] CHK005 - Is the handling of unknown (null) metrics defined, including the all-unknown pair? [Clarity, Spec §FR-002, Edge Cases]
- [x] CHK006 - Is the tie order (by id) and the no-winner case specified? [Clarity, Spec §FR-004]

## Requirement consistency

- [x] CHK007 - Do the refusal codes agree between the edge cases, the requirements and the contract (pool, profile including unknown and ungated profiles, input)? [Consistency, Spec §FR-006, contracts/cli.md]
- [x] CHK008 - Is the treatment of range profiles (weight 1 per term, ungated ones refused) consistent between clarifications, research and contract? [Consistency, Spec §Clarifications]

## Acceptance criteria and coverage

- [x] CHK009 - Is each success criterion tied to a named planted pool with a countable outcome, including a control where an honest improvement must still win? [Measurability, Spec §SC-001..003]
- [x] CHK010 - Is the plain composite's ranking of the hack included as a control, so the test shows the guard is needed? [Coverage, Spec §SC-001]
- [x] CHK011 - Are the pool size bounds and the minimum number of weighted metrics stated with reasons? [Edge Case, Spec §Edge Cases]

## Non-functional

- [x] CHK012 - Is the command stated read-only and offline? [Non-Functional, Spec §FR-007]
- [x] CHK013 - Is a size/time target given for the largest allowed pool? [Performance, plan.md Technical Context]
- [x] CHK014 - Is it stated that the result ranks metric fits and makes no musical quality claim, and that it rewards no move toward a typical value? [Assumption, research.md, Constitution VI]

## Notes

- Reviewed 2026-12-19; CHK007 needed the unknown/ungated profile refusal to name `evidence.composite.profile` (spec edge case fixed).
- `/speckit-implement` reads this state; it does not change the markers.
