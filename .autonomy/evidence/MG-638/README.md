# MG-638 whole-mix register planner: evidence

Slot build (Release plus the Qt-free core Release; no Debug build per the agent speed rules), branch
feat/mg-638-register-planner from main df3281c4.

- red-phase.log: core check failing before the planner bodies existed (stub lane table).
- lab-measurement.md / .json: collisions before/after on the 16 lab songs, seeds 1-3, as written and with
  REGISTERs removed (scripts/register_layout_measure.py; docs/lab read-only). The plan is never worse as written,
  is strictly lower on 11 of 16, and is lower on all 16 no-layout songs (each above 0.05).
- test-targeted.log: core.register_planner, cli.mgl_registers (3), test_mcp_registry, test_register_planner_dialog
  (6/6 Release).
- test-regressions*.log: Release regressions (mgl, lint, mcp, gui, ux, metric, studio, governance, docs, policy,
  palette, shell): the first pass found the expected inventory, IA catalogue, level table, panel reference and
  screenshot coverage updates for the new action and dialog (fixed in this branch). The final recheck has 15/15
  passing. governance.round2_audit and governance.ledger_extend_round5_negative timed out under load and passed
  when rerun alone.
- core-ctest-release.log: core Release suite 500/502. core.register_planner failed there on an unfinished
  convergence edit and passes in core-ctest-convergence.log. core.melody_guards fails on the base df3281c4 (the
  MG-627 legacy view fields); main fixes it in 4aa5451b, so it is not caused by this feature.
- mcp-refresh-goldens.log: interop goldens regenerated from midigenesis_mcp (tools/list gains mgl.registers).
