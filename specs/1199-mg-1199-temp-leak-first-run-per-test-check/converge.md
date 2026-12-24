# Converge: MG-1199 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (6).

Re-read on 8d6b3e0d23 after the gate-2 outside converge (fc642405e1, batch-02). Nothing that converge found has changed:
the remaining work is already open in tasks.md (T017, T018, and Convergence T019-T022), so this run appends no
duplicate tasks.

A test-harness feature: the entry point is CTest. Registration: tests/governance/CMakeLists.txt:594 (governance.temp_leak),
:599 (governance.temp_leak_extended), :605 (governance.temp_leak_selftest); subject lists tests/cmake/MidiGenesisParamTests.cmake:70-77.
Gate scope: tests/gate_scope.cmake:71-72 puts temp_leak, temp_leak_extended and temp_leak_selftest in the full-governance list.

| Item | Registered gate test (ctest-8d6b-names.tsv / join-r1-product.log) | Gap |
|------|---------------------------------------------------------------------|-----|
| FR-001 | per-test roots set through mg_test_stamp_command (MidiGenesisParamTests.cmake:80+) | root naming differs from spec (T022 open) |
| FR-002 | governance.r8_test_temp_reset (full;governance;tier_fast;tier_gate; Passed) | none |
| FR-003, FR-004, FR-005 | governance.temp_leak: labels full;governance;tier_fast;tier_gate, **not in the gate** (absent from the log) | **gap: not in the gate** (T019) |
| FR-006 | temp_leak.cmake:196 prints "cannot judge"; no self-test case asserts it | **gap: untested** (T021) |
| FR-007 | 13 default subjects (MidiGenesisParamTests.cmake:70-73), spec says 17; amendment 001 covers only the extended list | **gap: contradicts** (T020) |
| FR-008 | governance.temp_leak_extended: **not registered** in the 8d6b build (absent from ctest-8d6b-names.tsv) | **gap: not registered** |
| FR-009 | governance.temp_leak_selftest: `full`, not in the gate | (T019 gap) |
| FR-010 | evidence/ old-new comparison (one-time) | none |
| FR-011, FR-012, FR-013 | read in temp_leak.cmake and the registrations | none |
| SC-001 | timing never measured (T018 open); the check is outside the gate | **gap** |
| SC-002 | temp_leak_selftest, `full` | (T019 gap) |
| SC-003, SC-004, SC-005 | 13 vs 17 subjects | (T020 gap) |
| SC-006 | T017 open | open |

Money/privacy: none. Lost work: none (the check only reads temporary roots).
