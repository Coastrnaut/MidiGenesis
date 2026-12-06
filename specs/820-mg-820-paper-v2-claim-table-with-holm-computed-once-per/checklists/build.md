# Build Requirements Quality Checklist: Paper v2 claim table with Holm computed once per family

**Purpose**: Requirement-quality review of MG-820 (R6-242) before tasks; audience: the feature agent and the lead at
merge; depth: merge gate.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including the failure line (backed without a rule-holding contrast member, Holm per entry or twice, m differing from the preregistered count, rules differing from the frozen file)? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Are the contents of both outputs (family table and claim table, Markdown and JSON) specified field by field? [Completeness, Spec §Key Entities, data-model.md]
- [ ] CHK003 - Is the behaviour defined before any registered run (no result file at all)? [Completeness, Spec §Edge Cases]
- [ ] CHK004 - Is the relation between the two commands defined (what `table` reads, and what happens when the family table is missing or was made under other rules)? [Completeness, Spec §FR-003, contracts/claims.md]

## Requirement Clarity

- [ ] CHK005 - Are "family", "preregistered members", "raw p", "counted with p = 1" and "rule holds" defined precisely enough to compute without judgement? [Clarity, Spec §Definitions]
- [ ] CHK006 - Is the threshold of a rule defined when a support predicate states no `holm_p` bound? [Clarity, Spec §Definitions]
- [ ] CHK007 - Is the after-status precedence unambiguous when a family has several outcomes (contrary with support, null with not_run)? [Clarity, Spec §Definitions]
- [ ] CHK008 - Is "before status" tied to a named source and its allowed values? [Clarity, Spec §Definitions, Assumptions]

## Consistency with the frozen rules

- [ ] CHK009 - Do the after-status definitions match R2 of claim-table-rules.md (contrary, newly backed, null, census/check/by_construction/reanalysis and family-less contrast never move a status, not_run/not_estimable never null)? [Consistency, Spec §Definitions, FR-004]
- [ ] CHK010 - Do FR-001/FR-002 match R3 (Holm once over preregistered members, m preregistered, unrun counted p = 1 and named)? [Consistency, Spec §FR-002]
- [ ] CHK011 - Does the round-level requirement match R4 (Holm across all registered primaries with a family, threshold at least six)? [Consistency, Spec §FR-003, US2-6]
- [ ] CHK012 - Is R5 (no recorded result re-evaluated or edited; adjusted decision beside raw p) reflected in the requirements? [Consistency, Spec §FR-001, US1-4]
- [ ] CHK013 - Do spec, plan and contract use the same command names, file names, schema names and outcome words? [Consistency, contracts/claims.md, data-model.md]

## Error and Exit-code Semantics

- [ ] CHK014 - Are exit codes limited to the R6-061 classes (0, 2, 3, 5) with every verdict in `outcome`? [Exit codes, Spec §FR-006]
- [ ] CHK015 - Is each refusal (rules hash, registry problem, missing input, missing family table) mapped to its code, with "nothing written" stated? [Exit codes, Spec §FR-005, §Edge Cases, contracts/claims.md]

## Traceability

- [ ] CHK016 - Does every acceptance scenario map to one of the four named tests (governance.r6_family_holm_once, r6_claim_table_rules, r6_claim_table_no_instrument_backing, r6_claim_table_weights)? [Traceability, Spec §User Scenarios, SC-004]
- [ ] CHK017 - Are success criteria measurable (1e-12 agreement, 0 false backings, 80/80 reasons) and the evidence logs named? [Measurability, Spec §SC-001..003, Plan §Files]

## Constraints

- [ ] CHK018 - Are offline, 0 USD, no provider, Qt-free core untouched and no write under docs/lab/paper/ stated? [Constraints, Spec §FR-007, Clarifications, Plan §Constitution Check]
- [ ] CHK019 - Is the one-Holm rule (stats package only) stated? [Constraints, Spec §FR-008]
- [ ] CHK020 - Is the divergence (pass needs the frozen-build run after MG-769; files of record by MG-826; nothing written to evidence-release/ before) recorded with the open task named? [Assumption, Spec §Divergence note]

## Notes

- Items are requirement-quality questions; review them against spec.md, plan.md and contracts/ before /speckit-tasks.
