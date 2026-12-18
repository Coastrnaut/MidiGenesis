# Quickstart: validate MG-3607

1. Release build (agent preset, build token, below normal, `-j 8`).
2. `ctest --preset agent-ninja-release -R "^(core|mcp|cli)\.chart_identity$"`: all three pass.
   - `core.chart_identity`: the judgement on built-in cases (SC-1..SC-8, SC-10..SC-13, SC-6 determinism).
   - `mcp.chart_identity`: the MCP tool equals the core object on the fixtures (FR-10).
   - `cli.chart_identity`: exit codes and acceptance (a)-(e) on `tests/fixtures/chart/identity/`.
3. By hand: `midigenesis chart check --identity tests/fixtures/chart/identity/parent.mgchart
   tests/fixtures/chart/identity/cand-attack.mgchart --anchors tests/fixtures/chart/identity/anchors.json --json`:
   exit 5, `first_failure.check` is `attacks`. The same with `cand-pitch.mgchart`: exit 0.
4. Music's private checks (SC-9, amendment 001) are local only and recorded by hash; nothing private is committed.
