# Converge: MG-1354 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **converged**.

Entry points:
- Presenter: `mg_evidence bench-present --run DIR [--json]`: tools/evidence/cli.cpp:117 -> tools/evidence/commands.cpp:73
  `benchPresentCommand()` -> tools/evidence/bench_present.cpp:35 (B).
- Writer: the paid client's bench command (mg_real_validation `bench`), tests/tools/real_validation.cpp:6814 writes
  `replayed_requests` per cell row (:6822 A4 row 0).
Tests (all in the gate, Passed in join-r1-product.log): backlog.cap_0068.ac01_mark_compatible_endpoint_model_unver and
backlog.cap_0068.ac02_mark_replayed_cell_bench_record (evidence;tier_gate; tests/evidence/bench_present/bench_present.cmake, S),
test_real_validation_bench_replay (tier_gate; the writer with a mock bench and a checkpoint).

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001 | B:35 | cap_0068.ac01/ac02 | none |
| FR-002 | B:57 label by provider | cap_0068.ac01 | none |
| FR-003 | B:108 | cap_0068.ac01 (S:65-68) | none |
| FR-004 | real_validation.cpp:6814 | test_real_validation_bench_replay | none |
| FR-005 | B:82-96 | cap_0068.ac02 (S:86 total 3.0, 1.0 excluded) | none |
| FR-006 | B charged_usd_wire | cap_0068.ac02 (S:85-86) | none |
| FR-007 | B replay `unknown` | cap_0068.ac02 (S:94-96) | none |
| FR-008 | B:81 duplicate_cell | cap_0068.ac02 (S:99) | none |
| FR-009, FR-010 | B reads two files; planted mock records | both | none |
| SC-001..SC-004 | | as above | none |

The 13 task boxes are unticked although the work is on main (not this reader's to tick). Money: `usd_total` leaving out
replayed cells is in the gate. Privacy/lost work: none.
