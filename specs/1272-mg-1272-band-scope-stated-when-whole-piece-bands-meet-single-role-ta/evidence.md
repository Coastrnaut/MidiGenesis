# Evidence: MG-1272 (slot-1 Release build, 2026-12-12)

- `catalog.lab_band_scope` passed: c01 (lead), c02 (bass), c03 (drums) carry one warning per calibrated target with
  scope=whole_piece; c04 (explicit) scope=as_stated and no warning; whole-song material (no role) scope=whole_piece and
  no warning; every single role warns; planted "bass only" and "warn on every run" rules are both detected.
- Regenerated cycles: warnings c01 2, c02 2, c03 2, c06 1, c07 1, c08 1, c04/c05 0. MCP evaluate tools unchanged
  (reversible decision: pinned tool schemas; follow-up for whole-song MCP diagnose noted in spec Assumptions).

- Converge (2026-12-12): converged; every FR/SC and contract line traced to code and a passing test; tasks.md unchanged.
