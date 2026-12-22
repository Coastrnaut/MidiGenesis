# Paid-Answer Durability Checklist: MG-4048

**Purpose**: Unit tests for the requirements of keeping paid answers (spec, plan, contract)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory, not that code is done.

## Requirement Completeness

- [x] CHK001 Is the order "store each answer before the next request" stated as a requirement, not only as a goal? [Completeness, Spec §FR-001]
- [x] CHK002 Are all three ways a later request can end the action (failure, cut off, not one object) named? [Completeness, Spec §FR-002]
- [x] CHK003 Is the behaviour after a store failure specified (no further request, which error is reported)? [Completeness, Spec §FR-005]
- [x] CHK004 Is the crash case specified with what must be true before the next send and on reopening? [Completeness, Spec §US2]
- [x] CHK005 Is the AC-4 audit required as a deliverable with file and line for each place? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Is "the record states the requests really sent" defined so that the failed request counts? [Clarity, Spec §FR-003]
- [x] CHK007 Is the record shape for a partly stored action (outcome and the failure field) unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK008 Is the dialog wording requirement specific (stored count, asked count, the failure named)? [Clarity, Spec §FR-004]
- [x] CHK009 Is it clear which answers stop the action and which (refused by the role-result checks) do not? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 Do FR-002 and the edge case "refused answers do not stop" agree? [Consistency, Spec §FR-002, §Edge Cases]
- [x] CHK011 Do the contract's codes match the spec's named codes (`ctx.reply_malformed`, a cut-off code)? [Consistency, contracts/context-provider-seam.md]
- [x] CHK012 Is the unchanged count-1 behaviour consistent with "requests 1, not 0" for a first failure? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK013 Are SC-001..SC-004 measurable with counts a test can read (candidates, provider requests)? [Measurability, Spec §SC]
- [x] CHK014 Is the planted fault named so that it fails the person's-way test? [Measurability, Spec §FR-008]

## Scenario Coverage

- [x] CHK015 Is the person's way (studio window, dialog, MOCK behind the real chain) required for the acceptance test? [Coverage, Spec §FR-008]
- [x] CHK016 Is the all-good path required to stay unchanged? [Coverage, Spec §US1/3]
- [x] CHK017 Are hosts whose seam ignores the per-answer step covered? [Coverage, Spec §Edge Cases, plan]

## Non-Functional, Privacy and No-Resend

- [x] CHK018 Is "nothing is sent again by itself" stated for both the failed request and reopening? [Spec §FR-006]
- [x] CHK019 Are consent, budget and audit layers stated as unchanged, and no provider spend outside MOCK tests? [Assumption, Spec §Assumptions]
- [x] CHK020 Is the new record field stated as new-songs-only, with old records reading as before? [Assumption, Spec §Assumptions, data-model]

## Notes

- Review 2026-12-22 (builder): every item judged against spec, plan, data-model and contract.
- CHK011 failed first: the spec named no code for a cut-off reply while the contract had `ctx.reply_cut_off`; FR-002 now
  names both codes. All other items were met as written (CHK007 by the Clarifications Q2, CHK009 by Q1, CHK017 by the
  edge case "hosts that answer all alternatives at once" and the plan's last paragraph).
