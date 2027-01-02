# Tasks: Empty and cut-off replies are provider failures (MG-1366)

**Input**: spec.md, plan.md, data-model.md, contracts/reply-classification.md, research.md. The list of 2026-12-22 is replaced
(Clarifications 2026-12-31).

**CTest regex**: `^backlog\.cap_0080\.|^backlog\.cap_0521\.|^core\.plan_continuation$|^backlog\.cap_0007\.|^test_resilience$|refused_answer|^test_response_isolation_chain$|^ai\.long_plan_outline$`

**Planted faults** (as patches, not run before they are approved):
- PF-1 the empty rule removed: ac01 sees `ok` and a second request.
- PF-2 the 16-note reference run is not flagged: in `reference_guard_check ac01` (MG-2153).
- PF-3 `structured.truncated` or `tool.truncated` skipped: ac03 sees a cut-off reply accepted.

- [x] T001 (outside reader, closeout/reads-night-2.md section 26) [US1] The rule in `normalizeResponse`; the adapters say whether tools were offered (FR-001, FR-003)
- [x] T002 (outside reader, closeout/reads-night-2.md section 26) [US1] Cost without a usage in src/ai/keys/key_ring.cpp; the words in `adviseFailure` and `messageWithRemedy` (FR-001, FR-007)
- [x] T003 (outside reader, closeout/reads-night-2.md section 26) [US1] The editors keep `ctx.empty_reply` in src/orchestration/contextual_actions.cpp (FR-007)
- [x] T004 (outside reader, closeout/reads-night-2.md section 26) [US1] tests/ai/empty_reply_check.cpp ac01
- [x] T005 (outside reader, closeout/reads-night-2.md section 26) [US2] tests/ai/empty_reply_check.cpp ac03 (FR-002, FR-005)
- [x] T006 (outside reader, closeout/reads-night-2.md section 26) [US3] The AC-2 name for `reference_guard_check ac01` (FR-004)
- [ ] T007 Build and run the regex; the owner's yes to the new words; generated lists in the last commit
  Note for the reader (2027-01-01): every test of the regex Passed in gate 42 (MG-1807, run 20270101T234137Z at 994a631da9, test-product.log
  sha256 7aaedf8b70): backlog.cap_0080.ac01, ac02 and ac03 (no. 697, 6074, 698), backlog.cap_0521.ac01 and ac02 (6073, 6075), core.plan_continuation
  (6573), backlog.cap_0007.ac01 (696), test_resilience (1624), backlog.mg_4131.ac05_studio_refused_answer_kept (2848),
  test_response_isolation_chain (1751), ai.long_plan_outline (5723). The words have their yes: closeout/reads-g39-a.md, row MG-1366. The
  planted faults PF-1 to PF-3 have no log and no approval.
