# MG-3921 converge (2026-12-22, slot 5, reading only)

Read spec.md, plan.md, tasks.md, src/midi/smf.cpp:612-628 and tests/core_standalone/bank_order_roundtrip_check.cpp
(registered backlog.cap_0502.ac03_bank_select_before_program; passing in run t4 and failing with the product fault planted).
Constitution: change in src/midi (mg_core, Qt-free); offline; V1/V2 kept for reproduction.

| Item | Met by | Result |
|---|---|---|
| FR-001 at tick 0 (V3): every MSB, then every LSB, then the program, then the rest | smf.cpp:615 `if (v3)`; :620-622 bank group first; :625 stable_partition CC0 before CC32; :626 program next | met |
| FR-002 re-export byte-identical, roles kept | test :98-113 | met |
| FR-003 planted `program-first` fails the order check | test :93-96 | met |
| FR-004 no tick-0 bank, MSB-first banks and V1/V2 keep their bytes | stable_partition is a no-op on MSB-first or bankless groups; the change sits inside `if (v3)`; t4 ran smf/midi_/export/fidelity suites green (version corpus included) | met |
| FR-005 offline | in-process mg_core_tests | met |
| SC-001 both parts MSB, LSB, program (2 of 2) | test orderMiss for part A (49, LSB 2 then MSB 1 stored) and part B (drums, kit 25) | met |
| SC-002 re-export identical, both roles kept | test :112, :109 | met |
| SC-003 planted fault refused | test :96 | met |
| US1/AC1-AC4 | as SC-001 (AC1, AC2), SC-002 (AC3), SC-003 (AC4) | met |
| Edge: only an MSB or only an LSB | partition keeps the bank group first either way | met in code, no test (LOW) |
| Edge: two MSB values keep stored order | stable_partition | met in code, no test (LOW) |
| Edge: bank change after tick 0 not moved | partition bounded by zeroEnd (:619) | met in code, no test (LOW) |
| Edge: part without a bank, same bytes | as FR-004 | met |

Outcome: converged; three LOW edge notes. tasks.md unchanged.
