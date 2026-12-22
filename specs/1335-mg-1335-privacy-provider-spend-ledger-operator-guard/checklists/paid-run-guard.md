# Paid-Run Guard Checklist: Paid-run guards before the first send and after a spend refusal (MG-1335)

**Purpose**: Unit tests for the requirements of the build refusal before the first entry, the driver stop on a spend
refusal, the controls, the named existing coverage, operator-only paid runs, and the spend and privacy rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 Are both build refusals (wrong build, dirty tree) required with their codes? [Completeness, Spec §FR-001, FR-002]
- [ ] CHK002 Is "before the first send" defined as a measurable point (the first entry start)? [Completeness, Spec §Key Entities, FR-003]
- [ ] CHK003 Is what a refused run may still write stated (own records yes, spend journal and entries no)? [Completeness, Spec §Clarifications, FR-003]
- [ ] CHK004 Are the stop, the kept refused row and the no-automatic-attempt-2 rule all required? [Completeness, Spec §FR-005, FR-006]
- [ ] CHK005 Is the existing coverage on main named with what each piece covers and does not cover? [Completeness, Spec §Background]
- [ ] CHK006 Does the spec say plainly which part is operator-run and never done by an agent? [Completeness, Spec §Background]

## Requirement Clarity

- [ ] CHK007 Is "the driver" given one testable reading, with the reason the other driver is excluded? [Clarity, Spec §Assumptions]
- [ ] CHK008 Is "consecutive" resolved to a count? [Clarity, Spec §Clarifications, Edge Cases]
- [ ] CHK009 Is the spend reply identified concretely (HTTP 400 usage-limit body, zero tokens)? [Clarity, Spec §Key Entities]
- [ ] CHK010 Is the paid profile used by the AC-1 test named? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK011 Do the AC-1 codes agree between user story, FRs, contract and plan? [Consistency, Spec §US1, FR-001, contracts/guard-tests.md]
- [ ] CHK012 Do the AC-2 numbers (4 rows, 2 requests, rows 3-4 unstarted) agree between story, SC and data model? [Consistency, Spec §US2, SC-002, data-model.md]
- [ ] CHK013 Is the "no product change unless a test fails" rule consistent between FR-010 and the plan's source list? [Consistency, Spec §FR-010, plan.md]

## Acceptance Criteria Quality

- [ ] CHK014 Is each planted failure of the ledger (preflight after first send; later rows on the dead key) a measurable criterion? [Acceptance Criteria, Spec §SC-001, SC-002]
- [ ] CHK015 Are positive controls required so a test cannot pass by never running anything? [Acceptance Criteria, Spec §US1-4, SC-001]
- [ ] CHK016 Are both test names stated? [Traceability, Spec §Input, plan.md]

## Scenario and Edge Case Coverage

- [ ] CHK017 Is a 429 required not to count as a spend refusal and not to switch keys? [Coverage, Spec §FR-007, US2-3]
- [ ] CHK018 Is a non-spend 400 covered? [Coverage, Spec §US2-4, FR-007]
- [ ] CHK019 Is the zero-token booking question addressed without changing booking rules? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 Is a second refusal of the same cell tied to an existing rule? [Edge Case, Spec §Clarifications]

## Safety, Privacy and Spend Rules

- [ ] CHK021 Are reservation before send, no automatic resend and no silent provider or key switch kept? [Spend rules, Spec §FR-009]
- [ ] CHK022 Is loopback-only, and mocks never counting as real results, stated? [Safety, Spec §FR-008]
- [ ] CHK023 Is it stated that the tests never read a real key and the test key never reaches a record? [Privacy, Spec §FR-009, Edge Cases]
- [ ] CHK024 Is the rejected alternative (an endpoint seam on the paid client) justified on security grounds? [Assumption, Spec §Assumptions, research.md R3]

## Dependencies and Assumptions

- [ ] CHK025 Is the song-kind and lock question answered? [Assumption, Spec §Edge Cases]
- [ ] CHK026 Are files shared with sibling ids named, including the order rule with MG-1334's run lock? [Dependency, plan.md Shared with]
