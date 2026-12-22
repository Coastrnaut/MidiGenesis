# Paid-Run Guard Checklist: Paid-run guards before the first send and after a spend refusal (MG-1335)

**Purpose**: Unit tests for the requirements of the build refusal before the first entry, the driver stop on a spend
refusal, the controls, the named existing coverage, operator-only paid runs, and the spend and privacy rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are both build refusals (wrong build, dirty tree) required with their codes? [Completeness, Spec §FR-001, FR-002] — met: FR-001 wrong_build, FR-002 dirty_tree
- [x] CHK002 Is "before the first send" defined as a measurable point (the first entry start)? [Completeness, Spec §Key Entities, FR-003] — met: Key Entities 'Entry start' (first point a send can happen), FR-003 zero entries
- [x] CHK003 Is what a refused run may still write stated (own records yes, spend journal and entries no)? [Completeness, Spec §Clarifications, FR-003] — met: Clarifications Q3 and FR-003 (own records kept; spend journal byte-identical; no entry)
- [x] CHK004 Are the stop, the kept refused row and the no-automatic-attempt-2 rule all required? [Completeness, Spec §FR-005, FR-006] — met: FR-005 stop, FR-006 kept attempt 1 and no automatic attempt 2
- [x] CHK005 Is the existing coverage on main named with what each piece covers and does not cover? [Completeness, Spec §Background] — met: Background 'What is already on main' (four pieces, each with what it misses) and 'The gap'
- [x] CHK006 Does the spec say plainly which part is operator-run and never done by an agent? [Completeness, Spec §Background] — met: Background 'Who runs what' and Assumptions

## Requirement Clarity

- [x] CHK007 Is "the driver" given one testable reading, with the reason the other driver is excluded? [Clarity, Spec §Assumptions] — met: Assumptions (factory runner; mg_real_run excluded, no endpoint seam)
- [x] CHK008 Is "consecutive" resolved to a count? [Clarity, Spec §Clarifications, Edge Cases] — met: Clarifications Q5 and Edge Cases: the first refusal stops
- [x] CHK009 Is the spend reply identified concretely (HTTP 400 usage-limit body, zero tokens)? [Clarity, Spec §Key Entities] — met: Key Entities 'Spend refusal' (HTTP 400 usage-limit reply, zero tokens)
- [x] CHK010 Is the paid profile used by the AC-1 test named? [Clarity, Spec §Clarifications] — met: Clarifications Q1 (jan1 profile with planted spend journal)

## Requirement Consistency

- [x] CHK011 Do the AC-1 codes agree between user story, FRs, contract and plan? [Consistency, Spec §US1, FR-001, contracts/guard-tests.md] — met: US1 1-3, FR-001/FR-002 and contract cases all use wrong_build, wrong_build, dirty_tree
- [x] CHK012 Do the AC-2 numbers (4 rows, 2 requests, rows 3-4 unstarted) agree between story, SC and data model? [Consistency, Spec §US2, SC-002, data-model.md] — met: US2-1, SC-002 and the data-model table all say 4 cells, 2 requests, cells 3-4 unstarted
- [x] CHK013 Is the "no product change unless a test fails" rule consistent between FR-010 and the plan's source list? [Consistency, Spec §FR-010, plan.md] — met: FR-010 and plan Source Code ('only if ...' for run.cpp and factory_run.cpp)

## Acceptance Criteria Quality

- [x] CHK014 Is each planted failure of the ledger (preflight after first send; later rows on the dead key) a measurable criterion? [Acceptance Criteria, Spec §SC-001, SC-002] — met: SC-001 (zero entries start on refusal) and SC-002 (exactly 2 requests, later rows unstarted)
- [x] CHK015 Are positive controls required so a test cannot pass by never running anything? [Acceptance Criteria, Spec §US1-4, SC-001] — met: US1-4 clean control starts an entry (SC-001); US2 row 1 replies
- [x] CHK016 Are both test names stated? [Traceability, Spec §Input, plan.md] — met: spec Input and plan Summary name backlog.cap_0049.ac01_... and ac02_...

## Scenario and Edge Case Coverage

- [x] CHK017 Is a 429 required not to count as a spend refusal and not to switch keys? [Coverage, Spec §FR-007, US2-3] — met: FR-007 and US2-3
- [x] CHK018 Is a non-spend 400 covered? [Coverage, Spec §US2-4, FR-007] — met: US2-4 and FR-007 (existing failure handling)
- [x] CHK019 Is the zero-token booking question addressed without changing booking rules? [Edge Case, Spec §Edge Cases] — met: Edge Cases (booked under existing rules, no booking change)
- [x] CHK020 Is a second refusal of the same cell tied to an existing rule? [Edge Case, Spec §Clarifications] — met: Clarifications Q5 (attempt-ledger double-halt rule)

## Safety, Privacy and Spend Rules

- [x] CHK021 Are reservation before send, no automatic resend and no silent provider or key switch kept? [Spend rules, Spec §FR-009] — met: FR-009
- [x] CHK022 Is loopback-only, and mocks never counting as real results, stated? [Safety, Spec §FR-008] — met: FR-008 (loopback only; mocks never real results)
- [x] CHK023 Is it stated that the tests never read a real key and the test key never reaches a record? [Privacy, Spec §FR-009, Edge Cases] — met: FR-009 (never read a key) and Edge Cases (test value redacted from every record)
- [x] CHK024 Is the rejected alternative (an endpoint seam on the paid client) justified on security grounds? [Assumption, Spec §Assumptions, research.md R3] — met: Assumptions (endpoint seam would weaken the host allowlist) and research R3

## Dependencies and Assumptions

- [x] CHK025 Is the song-kind and lock question answered? [Assumption, Spec §Edge Cases] — met: Edge Cases 'Song kinds: not applicable'
- [x] CHK026 Are files shared with sibling ids named, including the order rule with MG-1334's run lock? [Dependency, plan.md Shared with] — met: plan 'Shared with' (run_preflight.cmake with MG-1334, run.cpp lock-then-preflight order, factory_run.cpp with MG-1378)
