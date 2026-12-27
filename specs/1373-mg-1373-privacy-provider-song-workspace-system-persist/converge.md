# Outside converge: MG-1373

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged**

Product entry points: `midigenesis factory` batch run (src/cli/factory_batch_cli.cpp:590) and the studio factory run page
(src/gui/factory_run_page.cpp:321, :453, :459; src/gui/factory_ask_view.cpp:251), all calling `runFactory`
(src/ai/factory/factory_run.cpp:809). On opening a run folder the runner takes the lock and calls `recoverSending`
(factory_run.cpp:895 -> src/ai/factory/factory_watch.cpp:213). The receipt is written after a valid reply
(factory_run.cpp:1529-1530).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result in join-r1-product.log) | (c) user-visible promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 receipt before record rewrite, no prompt/reply/credential | factory_batch_cli.cpp:590 -> factory_run.cpp:809 -> :1529 saveJson(reply-receipt.json) | backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r (tier_gate, Passed) | n/a | met |
| FR-002 adopt only when all checks hold | factory_run.cpp:895 -> factory_watch.cpp:213 -> :234-240 (replyReceiptMismatch at :187) | ac01 (Passed; plants adopt-without-hash-check, stale-prior-run-adopted red per tasks) | n/a | met |
| FR-003 recovery note `factory.recovered_from_disk`, one event, record untouched | factory_watch.cpp:240 | ac01 (Passed); core.factory_drills (tier_gate, Passed) | next_action "the reply was saved before the runner ended; it was checked and kept (not resent)"; drill message checked in core.factory_drills | met |
| FR-004 refused with first failed check | factory_watch.cpp:245 `receipt_refused` | ac01 (Passed, S1..S9) | n/a | met |
| FR-005 spend `unknown_at_bound`, worst-case counted | factory_watch.cpp:231; spendSoFar factory_run.cpp:519, used at :1039 | ac01 (Passed, SC-004 part 1) | n/a | met |
| FR-006 never send/resend/switch; reservation before send unchanged | recovery writes notes only (factory_watch.cpp:213-250) | ac01 (Passed, send counts) ; core.factory_run (Passed) | n/a | met |
| FR-007 folders without receipt take today's route | factory_watch.cpp:234 (receipt exists guard) | ac01 (Passed, C2/N1) | n/a | met |
| FR-008 planted routes only | tests | ac01 | n/a | met |
| FR-009 runs on open, not under a live runner; recovered counts finished | after lock take, factory_run.cpp:885-895 | ac01 (Passed, result done, exit 0) | n/a | met |
| FR-010 receipt kept; `receipt_unsaved` on failure | factory_run.cpp:1529-1530 | ac01 (Passed, R1) | n/a | met |
| SC-001..SC-004 | as above | ac01 (Passed); core.factory_drills (Passed) | | met |

Unticked T001, T002, T015, T017, T018 are housekeeping: the test is registered and ran in the gate;
governance.interface_index passed at this commit.

Gaps: 0.
