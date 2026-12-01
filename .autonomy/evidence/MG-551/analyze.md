# MG-551 analyze (spec.md, plan.md, tasks.md; read-only cross-check), 2026-12-01

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | spec Context vs plan Inputs | The context lists MG-543, MG-547 and MG-549 among the benchmarks, but they have no report schema to compare (MG-543 is a log, MG-547/549 are CTest checks) | Manifest lists them under `not_gated` with the reason; the summary prints that list (T001, T009) |
| U1 | Underspecification | MEDIUM | spec Edge Cases "host differs" | The MG-546 report records no logical-processor count or memory size, so "same host" cannot use all three fields | Compare CPU plus whichever of the two fields is recorded; print "not recorded" (T005) |
| U2 | Underspecification | LOW | spec Edge Cases | A row whose own status is failed (MG-550 error capture) is not named | Treat as "not measured" with the recorded error (T005) |
| T1 | Terminology | LOW | spec "16 MB" vs plan "16 MiB" | Unit drift in the memory allowance | Use 16 MiB (2^20 bytes) in the script and note |
| A1 | Ambiguity | LOW | spec Clarifications "16.7 ms" | The 16.7 ms target applies to a GPU path on a reference host, not available here | Raster rows report both 16.7 and 33 ms "on this host"; accelerated rows (software OpenGL) carry no target; blocker listed |

Coverage: FR-001 T001; FR-002 T006, T007; FR-003 T005, T008, T009; FR-004 T002, T005; FR-005 T003, T007; SC-001 T005;
SC-002 T002, T008; SC-003 T009; NFR-001..003 T011. Unmapped tasks: none.

Constitution: no conflicts (no C++, values per host, no claim beyond the host; offline).

Metrics: 5 FR + 3 SC + 3 NFR; 11 tasks; coverage 100%; ambiguities 1; duplications 0; critical 0.

Next: proceed to implement; remediation for I1, U1, U2, T1, A1 is inside the listed tasks.
