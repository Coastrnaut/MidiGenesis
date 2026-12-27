# Converge: MG-1350 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **converged**.

Entry point: `mg_evidence cap-prefix --capped FILE --uncapped FILE [--json]`: tools/evidence/cli.cpp:117 ->
tools/evidence/commands.cpp:74 `capPrefixCommand()` -> tools/evidence/cap_prefix.cpp:158 (C; usage :166, sealed paths
refused :171-172, refusals :33, unreadable :71).
Test: backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref (evidence;tier_gate; **Passed**),
tests/evidence/cap_prefix/cap_prefix.cmake (S), planted mock-labelled checkpoints in the paid-run client's line format.

| Item | Caller | Registered gate test | Promise text checked | Gap |
|------|--------|----------------------|----------------------|-----|
| FR-001, FR-002 | C:158 | cap_0064.ac01 equal pair, cap at first request, 1,000 dispatches (S:134, :186, :197) | "cap-prefix: pass cap_point=4 cap_code=... prefix=3 uncapped=7 mock=yes" (S:136) | none |
| FR-003, FR-004 | C differs / longer | cap_0064.ac01 (S:152-179) | "cap-prefix: fail evidence.cap_prefix.differs position=2" (S:155) | none |
| FR-005 | cell_mismatch | cap_0064.ac01 (S:219) | - | none |
| FR-006 | read only | cap_0064.ac01 (fails a case when a file is added, S:85) | - | none |
| FR-007 | report holds keys, digests, positions, codes | cap_0064.ac01 (no path in the report, S:139; inputs carry no prompt by design, S:3) | - | none |
| FR-008 | old route refused | cap_0064.ac01 (no settings line, request without request_hash, S:11-13, :41) | - | none |
| FR-009 | planted, mock-labelled | cap_0064.ac01 | - | none |
| SC-001, SC-002 (no cap point, cell mismatch, damaged, sealed path, paused, ...), SC-003, SC-004 | | cap_0064.ac01 (S:203-226) | yes | none |

All 14 task boxes are unticked although the code is on main. Money: the proof that a spend cap changed nothing before the
point where it stopped the run is in the gate. Privacy/lost work: none.
