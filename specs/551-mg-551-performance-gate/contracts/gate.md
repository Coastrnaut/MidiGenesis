# Contract: performance gate (MG-551)

| Command | Behaviour |
|---|---|
| `scripts/run-performance-gate.ps1 [-Quick] [-Out DIR]` | runs each benchmark of the manifest with its recorded arguments (Quick: reduced counts, labelled) from `build/windows-msvc/Release`, writes reports and logs into a new run folder, records commands, revision and exit codes, then runs `performance_gate.py run`; never overwrites an existing folder; each benchmark runs on its manifest platform (offscreen unless a real OpenGL context is needed; then no window is mapped on the desktop) and is killed after its `timeout_s` (its metrics are then not measured) |
| `python -I scripts/performance_gate.py run DIR` | writes DIR/gate.json and gate.md; exit 1 when a metric regressed or is missing |
| `python -I scripts/performance_gate.py check FILE` | validates a summary: schema, host metadata, every manifest metric exactly once, target results consistent with values, regressions listed, blockers present, complete flag consistent; exit 1 on violations |
| `python -I scripts/performance_gate.py --selftest DIR` | fixtures: valid accepted; no host, missing metric, false target claim, hidden regression refused; the regression rule flags a doubled p95 |
