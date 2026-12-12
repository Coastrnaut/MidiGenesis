# MG-1062 converge on main, 2026-12-12

Checked by reading main (db4cb7b6b) and the gate log of G-R8-11 (5bb6d3c08). No build, no test run.

- 12 FRs and 4 SCs checked, 1 finding.
- Finding (HIGH, missing): `evidence.r8_kit_regen_arms` is not registered on main and is in no test inventory of that gate.
  2ddb610dc registered it; the merges 7108f919b and 3b3b2ae87 kept the other side of `tests/evidence/CMakeLists.txt`.
  The script `tests/evidence/kit/regen_arms.cmake` and its run definition are still there. T017 appended.
- Met: `core.motif_continuity` passed in both the Release and the core step of that gate (FR-001..FR-007, SC-001, SC-002,
  SC-004); the operations are in `tools/evidence/kit/ops/registry.cpp` (FR-009) and in `old_runner/approved.json` (FR-011).
