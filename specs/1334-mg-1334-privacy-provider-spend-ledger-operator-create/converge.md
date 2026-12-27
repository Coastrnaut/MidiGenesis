# Converge: MG-1334 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (3; money: spend-stream checks, medium).

Entry points (mg_evidence, the experiment runner):
- `mg_evidence stream create | show | lock-check | hold`: tools/evidence/cli.cpp:117 -> tools/evidence/commands.cpp:76
  `spendStreamCommand()` -> tools/evidence/spend_stream.cpp:525.
- `mg_evidence run`: tools/evidence/run.cpp:336-343 takes the stream lock (`takeStreamLock`) before anything is written;
  `--stream-held yes` :339-340.
- `mg_evidence run-all`: tools/evidence/runall.cpp:328-330 takes the lock for the whole run, :447 passes `--stream-held yes`.
- Preflight step `stream`: tools/evidence/run_preflight.cpp:262-295 (stream_shared_ledger, stream_key_mismatch, key_fenced,
  over_stream_cap, stream_unreadable); old route note :359.
Tests: backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg (evidence;tier_gate; **Passed**;
tests/evidence/spend_stream/spend_stream.cmake, S: create_two, fence, again, secret, show, lock_check, shared_ledger, busy,
not_held). evidence.run_preflight_selftest (tests/evidence/run_preflight/run_preflight.cmake, P) is labelled
evidence;registered_run;tier_gate and did **not** run in join-r1-product.log. backlog.cap_0272.ac03_run_from_freeze_record Passed.

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001, FR-003, SC-001 | spend_stream.cpp:525 `stream create` | cap_0048.ac01 create_two (Passed) | none |
| FR-002 | create refusals | cap_0048.ac01 fence, again, secret (S:183-195) | none |
| FR-004, FR-005, SC-004 | `stream show`, `lock-check` | cap_0048.ac01 show, lock_check (S:217-230) | none |
| FR-006 shared ledger, key fenced | run_preflight.cpp:262-278 | cap_0048.ac01 shared_ledger, fence (S:230-268) | none |
| FR-006 stream_key_mismatch, over_stream_cap | run_preflight.cpp:295 | only P (run_preflight_selftest, not run) | **gap (money, medium): not in this gate run** |
| FR-007 single run | run.cpp:336-343 | cap_0048.ac01 busy (S:276-300) | none |
| FR-007 run-all holds the lock for the whole run | runall.cpp:328-330, :447 | no case runs `run-all` on a stream | **gap (money, medium): not tested** |
| FR-008, SC-005 old route `stream_unregistered` | run_preflight.cpp:359 | only P:383-388 (not run) | **gap (medium): not in this gate run** |
| FR-009, FR-010 | no send, no key read; planted folders, stand-in CLI | cap_0048.ac01 | none |
| FR-011 | run.cpp:339 | cap_0048.ac01 not_held | none |
| SC-002, SC-003 | | cap_0048.ac01 | none |

All 20 task boxes are unticked although the code is on main. Money: the parts not proven in this run are the cap ceiling
against the stream's cap file, the key-label match and run-all holding one lock for all its entries (a second run could
otherwise start on the same stream between entries). Privacy: a key-like label is refused and never echoed (secret case, Passed).
