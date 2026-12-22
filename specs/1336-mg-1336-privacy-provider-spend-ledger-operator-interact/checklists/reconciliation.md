# Reconciliation Requirements Checklist: Operator spend reconciliation (MG-1336)

**Purpose**: Unit tests for the requirements of the reconciliation (billing arithmetic, states, per-lane manifest,
replay neutrality, privacy and offline, old route)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Clarity

- [ ] CHK001 Are the rounding rules for every usage class and for the batch discount stated so that two readers compute the same micro-USD bill? [Clarity, Spec §FR-002]
- [ ] CHK002 Is "absent" defined apart from zero for every amount the report carries? [Clarity, Spec §FR-006]
- [ ] CHK003 Is the precision and comparison rule between the provider total and the billed total stated? [Clarity, Spec §FR-007]

## Requirement Completeness

- [ ] CHK004 Are all accounting-policy choices enumerated with the expected booking of each, including a request that is both cached and batched? [Completeness, Spec §FR-004, §FR-016]
- [ ] CHK005 Is every ledger settlement mapped to exactly one state, including a charged request without reported usage? [Coverage, Spec §FR-005, §FR-017]
- [ ] CHK006 Are per-lane comparisons defined for the dispatched, refused and replayed sets and for a lane present in only one source? [Completeness, Spec §FR-008, §FR-009]
- [ ] CHK007 Are refusal conditions and exit codes defined for every input file? [Completeness, Spec §FR-011]

## Requirement Consistency

- [ ] CHK008 Is the uncached-equivalent defined consistently with the MG-1153 B_ue of the same request? [Consistency, Spec §FR-003]
- [ ] CHK009 Do the reconcile rules keep reservation before send, no resend and no silent provider or key switch with the lane driver, without contradicting the read-only scope? [Consistency, Spec §FR-015]

## Acceptance Criteria Quality

- [ ] CHK010 Is replay neutrality stated as a measurable comparison of named totals? [Measurability, Spec §US3, §SC-003]
- [ ] CHK011 Is the independence of the answer key and the manifest from the product computation stated, so a shared error cannot pass? [Assumption, Spec §Clarifications]

## Edge Case Coverage

- [ ] CHK012 Do damaged ledger lines, unpriced classes, missing provider totals and unknown lanes each have a defined outcome? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK013 Are the privacy limits on report content stated (no prompt, answer, key, e-mail or path)? [Privacy, Spec §FR-013]
- [ ] CHK014 Is the operator-only work (reading the provider's page, running paid lanes) separated from agent work, with no live call planned? [Scope, Spec §Who does what, §FR-001]

## Dependencies & Assumptions

- [ ] CHK015 Is the old route stated: ledgers written before this feature are read unchanged and the existing journal read-out keeps its behaviour? [Old route, Spec §FR-014]

## Notes

- Items are judged one at a time against spec.md, plan.md and contracts/spend-reconcile.md; the note names the section.
