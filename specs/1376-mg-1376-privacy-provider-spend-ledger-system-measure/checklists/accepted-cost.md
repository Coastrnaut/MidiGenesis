# Accepted Cost Checklist: cost per accepted song (MG-1376)

**Purpose**: Requirements quality of the spend measurement: what is counted, unknown never zero, mock never real,
accepted definition, song-kind coverage, read-only, planted fault
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

## Requirement Completeness

- [ ] CHK001 Are retries, discards and fallbacks each defined by a closed rule? [Completeness, Spec §Clarifications Q2]
- [ ] CHK002 Are all per-song figures (attempts, retries, song cost, accepted attempt cost) listed? [Completeness, Spec §FR-004]
- [ ] CHK003 Are all run figures (accepted, attempts, total, discards, fallbacks, per accepted song) listed? [Completeness, Spec §FR-005]
- [ ] CHK004 Are the refusal and error codes of the report named? [Completeness, Spec §FR-007, Plan data-model]

## Requirement Clarity

- [ ] CHK005 Is "accepted" defined for both the default and the picks option, including an undelivered pick? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK006 Is the price of one attempt stated with its three bases (reported, worst case, unknown)? [Clarity, Spec §FR-002]
- [ ] CHK007 Is the number format (exact sums, 6 decimals at the end) stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 Do the worked numbers of US1 and US2 agree with FR-004/FR-005 and SC-001? [Consistency, Spec §US1, §US2, §SC-001]
- [ ] CHK009 Is the attempt price rule the same as the run's spend-so-far rule, so the report and the cap cannot disagree? [Consistency, Spec §Measured today, §FR-002]

## Acceptance Criteria Quality

- [ ] CHK010 Is the ledger's named failure (only the accepted attempt counted) a planted fault with an exact expected difference? [Traceability, Spec §US1 sc.3, §SC-002]
- [ ] CHK011 Are SC-001..SC-004 computable without judgement? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is a run with no accepted song specified (no division by zero)? [Edge Case, Spec §US2 sc.3]
- [ ] CHK013 Are an attempt still sending and an unreadable record specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a rerun after a replied attempt specified as a retry, not a new song? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Does the spec say which song kinds are covered and which keep their present reports? [Coverage, Spec §Edge Cases]

## Non-Functional (spend honesty and isolation)

- [ ] CHK016 Is unknown cost forbidden from counting as zero and required to mark totals "at least"? [Honesty, Spec §FR-002, §SC-003]
- [ ] CHK017 Is a mock run required to show 0 and say mock, with mixed folders refused? [Honesty, Spec §FR-007]
- [ ] CHK018 Is the report required to be read-only with no send, resend or provider contact? [Isolation, Spec §FR-001, §US3 sc.4]
- [ ] CHK019 Are planted folders only, zero outbound connections and no credential reads stated for every check? [Isolation, Spec §FR-009, §SC-004]
- [ ] CHK020 Are reservation before send, no resend and no silent route or key switch stated as unchanged? [Spend rule, Spec §Assumptions]

## Dependencies and Assumptions

- [ ] CHK021 Is the operator-run part named and kept out of agent work? [Scope, Spec §Assumptions]
- [ ] CHK022 Are the sibling ids MG-1338 and MG-1378 placed so no figure is computed twice? [Dependency, Spec §Assumptions, Plan Shared with]

## Notes

- Review each item one at a time against spec.md and plan.md and add a note naming the section that meets it.
