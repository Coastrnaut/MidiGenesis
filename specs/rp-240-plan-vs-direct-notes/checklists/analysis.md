# Research Analysis Checklist: RP-240 (children RP-333, RP-334, RP-335)

**Purpose**: Requirements-quality review of the RP-240 analysis spec and plan before tasks and analyze
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [research.md](../research.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is
done. Evaluated by the record's agent at the coordinator's request ("tick or fix every item"), 2026-12-12.

## Requirement Completeness

- [x] CHK001 - Does the spec require one outcome line for every one of the 38 findings rows, including rows dropped from the children? [Completeness, Spec §FR-001, §Scope]
- [x] CHK002 - Does the spec define the evidence each outcome type needs (file:line, ask parts, recorded result, exact question)? [Completeness, Spec §FR-002..FR-004]
- [x] CHK003 - Does the spec map every findings row to exactly one child or to "outside the children"? [Completeness, Spec §Scope]
- [x] CHK004 - Does the spec require a stated outcome and proposed status for each child against its acceptance line? [Completeness, Spec §FR-009, SC-006]
- [x] CHK005 - Are the rules file's required sections (rules with Why/From, Checklist items, Prompt guidance) specified? [Completeness, Spec §US3, FR-006]

## Requirement Clarity

- [x] CHK006 - Is "matched budget" defined in concrete terms (calls, samples, repairs, checks)? [Clarity, Spec §Assumptions, research.md §2]
- [x] CHK007 - Is it clear which arms need an owner ruling, including local-model arms? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is each owner question answerable yes/no or by a listed option, with its cost stated? [Clarity, research.md §4, SC-003]
- [x] CHK009 - Is the boundary between a `proposed` ask and an `owner` row stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Does the matched design use the sample counts named in RP-333's acceptance (k = 8 and 32)? [Consistency, research.md §2; fixed in this step: was k = 1, 8]
- [x] CHK011 - Are output paths consistent across spec, plan, data model and quickstart (brief v2 paths)? [Consistency]
- [x] CHK012 - Do the per-row outcome counts in research.md §5 sum to 38 and agree with the child mapping in §6? [Consistency, research.md §5-6]

## Acceptance Criteria Quality

- [x] CHK013 - Are success criteria countable (38 of 38, 5-25 rules, under 8 KB, 3 children)? [Measurability, Spec §SC-001..SC-006]
- [x] CHK014 - Can scope compliance (allowed paths only, no ledger edit) be checked objectively? [Measurability, Spec §FR-008, quickstart.md step 5]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are rows with an empty source path and rows whose reopen_if mismatches the summary addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the handling of not_estimable recorded results defined (state, not evidence)? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the exploratory status of RC1 results addressed where they reopen text? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are rows needing a human listener or corrector given a defined outcome? [Coverage, Spec §FR-003]

## Non-Functional and Hard Rules

- [x] CHK019 - Are the holdout prohibition and the never-open list stated as requirements? [Security, Spec §FR-007]
- [x] CHK020 - Are no-build, no-run, no-spend and no-download constraints stated? [Constraint, Spec §FR-007, plan Constitution Check]
- [x] CHK021 - Is the quote limit (15 words) and the no-attribution rule covered? [Constraint, Spec §US3, plan §Constitution VII]

## Dependencies and Assumptions

- [x] CHK022 - Are the recorded result locations named (MidiGenesis-out rc1 folders, x8-results, argument nodes)? [Dependency, plan Technical Context, research.md §1]
- [x] CHK023 - Is the assumption that engineering may already cover an ask stated, with how such rows end? [Assumption, Spec §Assumptions]

## Notes

- CHK010 failed on first reading and was fixed in research.md (sample counts and Q-A cost). All 23 items ticked.
