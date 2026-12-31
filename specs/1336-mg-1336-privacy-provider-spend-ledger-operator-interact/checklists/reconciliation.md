# Reconciliation Requirements Checklist: Operator spend reconciliation (MG-1336)

**Purpose**: Unit tests for the requirements of the reconciliation (billing arithmetic, states, per-lane manifest,
replay neutrality, privacy and offline, old route)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Clarity

- [x] CHK001 Are the rounding rules for every usage class and for the batch discount stated so that two readers compute the same micro-USD bill? [Clarity, Spec §FR-002] — met after fix: FR-002 (per-class round up, one rounding of the discount, fees after) and contracts/spend-reconcile.md "Amounts"
- [x] CHK002 Is "absent" defined apart from zero for every amount the report carries? [Clarity, Spec §FR-006] — met: FR-006 and data-model.md header ("absent values are JSON null, never 0")
- [ ] CHK003 Is the precision and comparison rule between the provider total and the billed total stated? [Clarity, Spec §FR-007] — met: FR-007 and Clarifications Q1 (`unit_micros`, round half up, then exact) (open again 2026-12-31: FR-001, FR-007, SC-001 and the Edge Cases have new sentences, for a reader to judge)

## Requirement Completeness

- [x] CHK004 Are all accounting-policy choices enumerated with the expected booking of each, including a request that is both cached and batched? [Completeness, Spec §FR-004, §FR-016] — met after fix: FR-004 (cached picks the base, batch applies the factor), FR-016 values, contract "Amounts" expected_booking
- [x] CHK005 Is every ledger settlement mapped to exactly one state, including a charged request without reported usage? [Coverage, Spec §FR-005, §FR-017] — met after fix: FR-005 (`billed` with absent amount and `spend.usage_missing`), FR-017 mapping, data-model.md state table
- [x] CHK006 Are per-lane comparisons defined for the dispatched, refused and replayed sets and for a lane present in only one source? [Completeness, Spec §FR-008, §FR-009] — met: FR-008 (dispatched and refused sets, lane in one source only), FR-009 (replayed set), Edge Cases (`unknown_lane`, `provider_total_missing`)
- [ ] CHK007 Are refusal conditions and exit codes defined for every input file? [Completeness, Spec §FR-011] — met: FR-011, FR-016 and contracts/spend-reconcile.md "Order of checks" (one code per file) (open again 2026-12-31: FR-001, FR-007, SC-001 and the Edge Cases have new sentences, for a reader to judge)

## Requirement Consistency

- [x] CHK008 Is the uncached-equivalent defined consistently with the MG-1153 B_ue of the same request? [Consistency, Spec §FR-003] — met after fix: FR-003 now names B_ue with fees; research.md R2 matches the token-bound rounding
- [x] CHK009 Do the reconcile rules keep reservation before send, no resend and no silent provider or key switch with the lane driver, without contradicting the read-only scope? [Consistency, Spec §FR-015] — met: FR-015 and FR-001; plan Constitution Check III

## Acceptance Criteria Quality

- [x] CHK010 Is replay neutrality stated as a measurable comparison of named totals? [Measurability, Spec §US3, §SC-003] — met: User Story 3 scenarios 2-3 (billed, booked, held totals; byte-identical rerun), FR-009, FR-010, SC-003
- [x] CHK011 Is the independence of the answer key and the manifest from the product computation stated, so a shared error cannot pass? [Assumption, Spec §Clarifications] — met: Clarifications Q3 and Q5; research.md R4

## Edge Case Coverage

- [x] CHK012 Do damaged ledger lines, unpriced classes, missing provider totals and unknown lanes each have a defined outcome? [Edge Case, Spec §Edge Cases] — met: Edge Cases bullets 3-5 and "Quarantined (damaged) ledger lines"; data-model.md finding codes

## Non-Functional Requirements

- [ ] CHK013 Are the privacy limits on report content stated (no prompt, answer, key, e-mail or path)? [Privacy, Spec §FR-013] — met: FR-013; plan Constraints (open again 2026-12-31: FR-001, FR-007, SC-001 and the Edge Cases have new sentences, for a reader to judge)
- [ ] CHK014 Is the operator-only work (reading the provider's page, running paid lanes) separated from agent work, with no live call planned? [Scope, Spec §Who does what, §FR-001] — met: "Who does what", FR-001, quickstart.md operator paragraph (open again 2026-12-31: FR-001, FR-007, SC-001 and the Edge Cases have new sentences, for a reader to judge)

## Dependencies & Assumptions

- [x] CHK015 Is the old route stated: ledgers written before this feature are read unchanged and the existing journal read-out keeps its behaviour? [Old route, Spec §FR-014] — met after fix: FR-014 now covers the existing read-out; plan Testing names `core.budget_journal_faults` as regression

## Notes

- Items are judged one at a time against spec.md, plan.md and contracts/spend-reconcile.md; the note names the section.
