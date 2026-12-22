# Accepted Cost Checklist: cost per accepted song (MG-1376)

**Purpose**: Requirements quality of the spend measurement: what is counted, unknown never zero, mock never real,
accepted definition, song-kind coverage, read-only, planted fault
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

## Requirement Completeness

- [x] CHK001 Are retries, discards and fallbacks each defined by a closed rule? [Completeness, Spec §Clarifications Q2] — met: Clarifications Q2
- [x] CHK002 Are all per-song figures (attempts, retries, song cost, accepted attempt cost) listed? [Completeness, Spec §FR-004] — met: FR-004
- [x] CHK003 Are all run figures (accepted, attempts, total, discards, fallbacks, per accepted song) listed? [Completeness, Spec §FR-005] — met: FR-005
- [x] CHK004 Are the refusal and error codes of the report named? [Completeness, Spec §FR-007, Plan data-model] — met after fix: FR-007 and Edge Cases now name every code; data-model.md Error codes

## Requirement Clarity

- [x] CHK005 Is "accepted" defined for both the default and the picks option, including an undelivered pick? [Clarity, Spec §FR-003, §Edge Cases] — met: FR-003, Clarifications Q1, Edge Cases (undelivered pick)
- [x] CHK006 Is the price of one attempt stated with its three bases (reported, worst case, unknown)? [Clarity, Spec §FR-002] — met: FR-002
- [x] CHK007 Is the number format (exact sums, 6 decimals at the end) stated? [Clarity, Spec §FR-006] — met: FR-006

## Requirement Consistency

- [x] CHK008 Do the worked numbers of US1 and US2 agree with FR-004/FR-005 and SC-001? [Consistency, Spec §US1, §US2, §SC-001] — met: 0.10+0.20+0.30=0.60; 0.60+0.55+0.25=1.40; 1.40/2=0.70; picks 1.40/1
- [x] CHK009 Is the attempt price rule the same as the run's spend-so-far rule, so the report and the cap cannot disagree? [Consistency, Spec §Measured today, §FR-002] — met: Measured today bullet 2 and FR-002 use the spend-so-far rule; research R1

## Acceptance Criteria Quality

- [x] CHK010 Is the ledger's named failure (only the accepted attempt counted) a planted fault with an exact expected difference? [Traceability, Spec §US1 sc.3, §SC-002] — met: US1 scenario 3 (0.30 against 0.60), SC-002
- [x] CHK011 Are SC-001..SC-004 computable without judgement? [Measurability, Spec §SC] — met: SC-001 exact values, SC-002..SC-004 counts

## Scenario and Edge Case Coverage

- [x] CHK012 Is a run with no accepted song specified (no division by zero)? [Edge Case, Spec §US2 sc.3] — met: US2 scenario 3
- [x] CHK013 Are an attempt still sending and an unreadable record specified? [Edge Case, Spec §Edge Cases] — met: Edge Cases bullets 2-3
- [x] CHK014 Is a rerun after a replied attempt specified as a retry, not a new song? [Edge Case, Spec §Edge Cases] — met: Edge Cases rerun bullet
- [x] CHK015 Does the spec say which song kinds are covered and which keep their present reports? [Coverage, Spec §Edge Cases] — met: Edge Cases song kinds bullet

## Non-Functional (spend honesty and isolation)

- [x] CHK016 Is unknown cost forbidden from counting as zero and required to mark totals "at least"? [Honesty, Spec §FR-002, §SC-003] — met: FR-002, SC-003
- [x] CHK017 Is a mock run required to show 0 and say mock, with mixed folders refused? [Honesty, Spec §FR-007] — met: FR-007, Clarifications Q5
- [x] CHK018 Is the report required to be read-only with no send, resend or provider contact? [Isolation, Spec §FR-001, §US3 sc.4] — met: FR-001, US3 scenario 4
- [x] CHK019 Are planted folders only, zero outbound connections and no credential reads stated for every check? [Isolation, Spec §FR-009, §SC-004] — met: FR-009, SC-004
- [x] CHK020 Are reservation before send, no resend and no silent route or key switch stated as unchanged? [Spend rule, Spec §Assumptions] — met: Assumptions bullet 2

## Dependencies and Assumptions

- [x] CHK021 Is the operator-run part named and kept out of agent work? [Scope, Spec §Assumptions] — met: Assumptions bullet 1; plan Splits
- [x] CHK022 Are the sibling ids MG-1338 and MG-1378 placed so no figure is computed twice? [Dependency, Spec §Assumptions, Plan Shared with] — met: Assumptions bullet 3; plan Shared with

## Notes

- Review each item one at a time against spec.md and plan.md and add a note naming the section that meets it.
