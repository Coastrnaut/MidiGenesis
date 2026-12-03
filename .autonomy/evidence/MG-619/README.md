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

Post-merge of main (d967bd4b, merge af9ca043) plus convergence tasks T019 (theme bars measured in the meter of the first
section that plays the theme) and T020 (bounded-output test):
- post-merge-configure.log, post-merge-build-release.log: Release reconfigure + incremental build, exit 0.
- post-merge-ctest-release-targeted.log: Release, 191/191 tests matching mgl|mcp|role_tool|cli.
- post-merge-core-configure.log, post-merge-build-core-release.log, post-merge-ctest-core-release.log: core-only
  Release, 62/62 tests matching core.mgl|cli.mgl.
- post-merge-ctest-governance-docs.log: ctest -R "^(governance|docs)\." after the merge.
  Result: 98/103 passed. The 5 failures (governance.ledger_validator, ledger_extend_negative, round3_migration_negative,
  round4_migration_negative, handoff_negative) come from main's Round 5 ledger extension (MG-612..643) against fixtures
  that end at MG-611; this branch changes no ledger, autocreator, scripts/ or tests/scripts/ input (handoff_negative is
  a cp1252 console encoding error in the parallel runner). For the lead, not MG-619 scope.

Second merge of main (MG-614 + MG-615 merged, revision in post-merge2-revision.txt): clean merge, reconfigure + build
exit 0 with 0 warnings; post-merge2-ctest-release-targeted.log 191/191, post-merge2-ctest-core-release.log 62/62.
