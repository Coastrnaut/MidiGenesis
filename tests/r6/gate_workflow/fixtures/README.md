# MG-841 gate workflow fixtures

- `run-gates-ps1-gate-manifest.json`: byte copy of `.autonomy/evidence/MG-663/20261204T175918Z/manifest.json`, a real
  batch-gate manifest written by `scripts/run-gates.ps1` (worktree mode, the six owner steps, an existing Release build
  cache, UTF-8 with BOM and CRLF). `governance.r6_gate_workflow_manifest_equal` compares the key order of a
  `cmake/gate.cmake` manifest with it (shape mode: each step object reduced to one marker).
- `default-step-commands.txt`: the six `command` strings of that manifest, one `<step>: <command>` line each; the
  new runner must record the same strings for the default steps (with CMAKE_BUILD_PARALLEL_LEVEL unset).

Both are kept byte-exact (`.gitattributes`: `-text`).
