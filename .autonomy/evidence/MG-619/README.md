# MG-619 MGL plan lint - evidence

Branch feat/mg-619-plan-lint (slot-5), base 37ce0575 (pre-merge of main). Release + Qt-free core Release only (no Debug,
per the Round 5 agent rules); MSVC /W4 /WX clean (0 warnings in build-release.log).

- red-phase.log: tests written first; lint.cpp held out, CLI --lint and MCP mgl.lint absent: core.mgl_lint and
  test_mcp_registry not runnable (link errors), 5 cli.mgl_lint_* failing, cli.mgl_lint_off_unchanged passing.
- build-release.log, ctest-release-targeted.log: Release, 191/191 tests matching mgl|mcp|role_tool|cli.
- build-core-release.log, ctest-core-release.log: core-only Release, 62/62 tests matching core.mgl|cli.mgl.
- mgl-lint-check-output.log: core.mgl_lint output incl. the pre-MG-616 corpus baseline (21 plans, findings expected).
- cli-p0-lint.log: CLI lint on the reconstructed P0 round-0/round-1 plans and one final plan.
- engine-probe.log: measured engine register minimums and polyphony behind lint.band.sustained_overlap.
- Governance/docs: ctest -R "^(governance|docs)\." 98/98 passed (run before the final rebuild; no governance inputs
  changed afterwards).

Limitations: P0 round-0/1 plans are reconstructions (labelled); P1a refused Qwen text was not kept, classes are
reproduced; the repaired-corpus assertion waits for MG-616; the gate range follows the role-only gate until MG-618.
