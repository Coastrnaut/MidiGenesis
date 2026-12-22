# Convergence: MG-2830

Converged: the implementation satisfies the spec, plan and tasks. tasks.md unchanged.

| Item | Evidence |
|---|---|
| FR-001/FR-002 | keyReportJson (src/evolution/lab_commands.cpp) adds `denominator` {basis, total_ticks, excluded_tracks} and `tracks` [name, role, program, ticks, pc_ticks] in the loop the histogram already used |
| FR-003, SC-003 | cli.mg2830_p001_fsharp_joined checks the per-track sums and all 12 shares within the 6-decimal rounding on A1 and A2 |
| FR-004, SC-001 | tests/fixtures/lab/mg2830-p001-key-report.json produced from the built binary and compared exactly (A1 1,453,120 ticks, A2 1,454,080 ticks, 4 pitched tracks each) |
| FR-005, SC-002 | F# = 0 ticks on every track of both arms (share 0.0, below 0.01) |
| FR-006, SC-005 | additive fields only; no generator, golden or song changed; cli.r6_lab_arm_* and cli.r6_studio_lab_commands pass |
| FR-007 | offline; MG_NO_LIVE_CALLS=1 |
| SC-004 | both planted faults caught (evidence/planted-faults.md) |

Note (no task): P001 has no drum track, so the test also runs P005 (house, one drum track) on A1 to make the "drums counted" fault visible. This serves SC-004 and changes no product behaviour.

Checked: 7 FR, 5 SC, plan touch-points. Constitution: no conflict (mg_core stays Qt-free; no generator change). Findings: 0.
