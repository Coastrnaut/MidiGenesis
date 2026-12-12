# MG-841 gate workflow fixtures

What this is: gate workflow fixtures: a real gate manifest and its default step commands, kept byte for byte.
How to run it: nothing to run here; the gate workflow tests compare against them (run with `ctest --preset
windows-msvc-release`).

- `run-gates-ps1-gate-manifest.json`: byte copy of `.autonomy/evidence/MG-663/20261204T175918Z/manifest.json`, a real
  batch-gate manifest written by `scripts/run-gates.ps1` (worktree mode, the six owner steps, an existing Release build
  cache, UTF-8 with BOM and CRLF). `governance.r6_gate_workflow_manifest_equal` compares the key order of a
  `cmake/gate.cmake` manifest with it (shape mode: each step object reduced to one marker).
- `default-step-commands.txt`: the six `command` strings of that manifest, one `<step>: <command>` line each; the
  new runner must record the same strings for the default steps (with CMAKE_BUILD_PARALLEL_LEVEL unset). Since the owner's
  rerun-once rule (2026-12-04) both runners add `--repeat until-pass:2` to the two ctest steps, so those two lines carry it.
  Since MG-1201 (owner 2026-12-11) the core-test-release line also carries the core filter, which keeps the core,
  unit, regression, policy and perf tests plus `cli.version` and `cli.reproduce` (its exact text is in
  `default-step-commands.txt`); the other lines are unchanged.

Both are kept byte-exact (`.gitattributes`: `-text`).
