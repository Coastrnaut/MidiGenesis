# Tasks: A call that was never sent costs nothing in the audit export

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

**How it really went**: the code and the tests of Story 1 were written together in commit bdfd47e30d, before this revision of the spec. The tests were not run red before the code. Green log: `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. "In the log" below means a line with "Passed" in that file.

## Phase 1: Setup

- [ ] T001 Register backlog.mg5035.not_sent_costs_nothing in tests/privacy_provider.cmake (written; in the log)

## Phase 2: User Story 1, the cost of a group stays known (P1)

**Independent test**: the part `not_sent` of audit_export_identity_check.

- [ ] T002 [US1] Six refused calls, seven doubtful calls and a mixed group of 2.00 USD in tests/ai/audit/audit_export_identity_check.cpp (FR-001, FR-002, SC-001, SC-002; written, in the log)
- [ ] T003 [US1] `neverSent` and the entries `not_sent` and `not_sent_calls` in src/ai/consent/audit.cpp (FR-001, FR-002; written)
- [ ] T004 [US1] Exports without such a call keep their bytes and hold no content (FR-003, FR-004): core.r6_audit_fields, backlog.r8_373.ac01, backlog.r8_373.ac03 and backlog.r8_374.ac07 (all four in the log)

## Phase 3: User Story 2, the session total says the same (P2)

**Independent test**: one refused call beside an answered one in the session total.

- [ ] T005 [US2] First a case in tests/core_standalone/mg3080_audit_cost_check.cpp: a refused call is `known` with 0, an amount set aside for it is unused, a doubtful call stays `unbounded` (FR-005, SC-003). Red: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-red.log, backlog.rr19_0014.ac01
- [ ] T006 [US2] Ask the shared rule in `auditCostReview`, src/ai/consent/audit_cost.cpp (FR-005). Green: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-green-core.log, backlog.rr19_0014.ac01

## Phase 4: Finish

- [ ] T007 Words for the case in the row of `audit export` in docs/cli/README.md and the two entries in the output description in src/cli/studio/studio_audit.cpp, after the owner's yes, as it is a sentence about money; then renew the generated command catalog (FR-006)
- [ ] T008 Run what the log doesn't hold: backlog.rr19_0014.ac01 and ac01_host, backlog.cap_0052.ac01_show_cost_accepted_output and ac05_show_cost_accepted_output, backlog.mg4842.* and the studio audit export tests that start the program (tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt)
- [ ] T009 Planted faults, after the owner's yes, not run: C:/GIT/MidiGenesis-tmp/closeout/plants-small/5035-unknown-again.patch and 5035-doubt-is-free.patch must each turn backlog.mg5035.not_sent_costs_nothing red
- [ ] T010 A planted fault for T006 (the session total keeps its own rule) must turn the case of T005 red: closeout/plants-small/5035-total-keeps-own-rule.patch, written, not run
- [ ] T011 [P] Two edge cases without a test, in tests/ai/audit/audit_export_identity_check.cpp: a failed practice call costs 0 without the mark, and a failure with a reported usage is still priced (found by the analyze step)

## Dependencies

T001 to T004 belong to one commit. T005 before T006, then T007 and T010. T008, T009 and T011 need nothing else. Story 1 alone is the smallest useful part. Nothing runs side by side: one builder, one build tree.

## Checked against the code (implement step, 2027-01-01, tip 3e7b7536d0; no code changed, no box ticked)

- T001, T002, T003: present as described. T004: the four tests are in the log. An independent reader decides on the boxes.
- T005, T006, T007, T010, T011: not in the code. T008, T009: not run.
- The checklists were open on purpose when this step ran; the coordinating session asked for that order.
- Converge step, same day: the gaps in the code are the ones of T005 to T007 and T011; no new task.
