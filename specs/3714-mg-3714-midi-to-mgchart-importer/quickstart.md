# Quickstart: MG-3714

1. Build: agent-ninja-release through the build token.
2. `ctest --preset agent-ninja-release -R "^(core\.chart_import|cli\.chart_import|core\.chart_reference|core\.chart_lossless|mcp\.)"`
3. Manual: `midigenesis chart-import planted.mid --out s.mgchart` then `midigenesis midi-export s.mgchart --dialect funk
   --out s.mid`; compare with `core.chart_import`'s fixture comparison.
Expected: all pass; reruns byte-identical.

## Results (2026-12-18, slot-6, Release Ninja build)

- Targeted tests: 150 chart, MCP, CLI and boundary tests pass (after the MCP input limit fix and the goldens), and
  core.chart_import, cli.chart_import, mcp.chart_cli_parity, core.unspecified_order, docs.check, docs.jargon_check and
  governance.r6_test_honesty pass after the follow-up fixes.
- agent-ninja-product: everything else passes. These failures are not from this branch: governance.cmake_script_policy
  (tests/qt/studio_startup_workspace.cmake) and governance.r7_thin_wrappers
  (scripts/experiments/review/tests/runner_equiv_test.py), both merged in from main. These are left to the lead's
  regeneration on main (cmake/regen_generated.cmake): governance.interface_index, governance.r6_studio_action_audit
  and docs.r6_studio_action_audit (the committed audit has no chart-import row yet).
- Dev check (not committed; outputs deleted): 200 Lakh files from folds 1-4 (never fold 0), chart-import then
  midi-export: 197 ok, 1 chart.import.no_section_cut, 2 chart.import.too_many_lanes.
