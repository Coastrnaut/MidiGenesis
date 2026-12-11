# Provider Safety Checklist: MG-1208 CLI model provider

**Purpose**: Requirements-quality review of the CLI provider and its factory integration against owner rulings Q2-Q8
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Is every entry point that may build a CLI chain named, and every other refused with one code? [Completeness, Spec §FR-009, Q2]
- [x] CHK002 Are all request shapes the provider refuses listed (turns, tools, tool results, output schema)? [Completeness, Spec §FR-002]
- [x] CHK003 Are all cell-record fields listed, including attempt and switched_from for Q4? [Completeness, Spec §FR-007]
- [x] CHK004 Is the consent requirement stated for both the provider and the factory build? [Completeness, Spec §FR-003, §US3]
- [x] CHK005 Are the factory options that are incompatible with the CLI named? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 Is the order of the provider's pre-start checks defined? [Clarity, Contract]
- [x] CHK007 Is "not billable per token" defined in terms of what the budget layer does? [Clarity, Spec §FR-010]
- [x] CHK008 Is the argv hash input (joining rule) defined so two runs can be compared? [Clarity, Spec §FR-007]
- [x] CHK009 Is the "CLI host" of Q2 defined for a local program? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 Is the provider kind decision consistent with the consent rule and the separate-arm rule (Q5)? [Consistency, Spec §Clarifications]
- [x] CHK011 Are failure codes the same in the spec, contract and data model? [Consistency]
- [x] CHK012 Do the layers listed in US1 match FR-008 (no account failover, key ring or payload binding)? [Consistency, Spec §US1, §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the behaviour defined when the run fails (record still kept, nothing resent)? [Coverage, Spec §Edge Cases, §FR-006]
- [x] CHK014 Is the void or API-key-source outcome marked so the lane counts it as not started? [Coverage, Spec §Edge Cases]
- [x] CHK015 Is a cancel before the run and during the run covered? [Coverage, Spec §US2]
- [x] CHK016 Is the switch to the CLI defined as a lane action only, never the provider's (Q4)? [Coverage, Spec §Owner rulings]

## Non-Functional (privacy, evidence)

- [x] CHK017 Does the spec forbid reply text, prompt text and credential values in the record (Q6)? [Privacy, Spec §SC-004]
- [x] CHK018 Is the transcript location limited to the caller's out/ run folder with only its hash recorded (Q7)? [Privacy, Spec §FR-007, Q7]
- [x] CHK019 Are the isolation flags and variables recorded on every cell (Q8)? [Evidence, Spec §FR-007]
- [x] CHK020 Is mock labelling required for every response and record from the fake (constitution: mocks never count)? [Evidence, Spec §FR-012]
- [x] CHK021 Is the CLI version required on every record (Q5)? [Evidence, Spec §US1]

## Dependencies & Assumptions

- [x] CHK022 Are the dependencies on MG-1206, MG-1207 and MG-1209 (auth mode) stated? [Dependency, Spec §Key Entities]
- [x] CHK023 Is the lane driver's ownership of the weekly usage rule stated (Q3)? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-11: CHK006 fixed (FR-013 states the pre-start check order, matching the contract); all other
  items met as written. 23/23.

- `/speckit-implement` reads these markers; it does not change them.
