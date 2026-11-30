# Contract: regression_tool (test tool, mg_core only)

| Command | Behaviour | Exit |
|---|---|---|
| `regression_tool check <repo>` | recompute; compare with highest `tests/fixtures/regression/library_vN.txt`; evaluate contrasts and exceptions; compare round-1 references | 0 ok, 1 mismatch/failed contrast/missing reference |
| `regression_tool check-file <repo> <pins>` | same, against an explicit pin file | 0 / 1 |
| `regression_tool report <repo>` | print every pin line, contrast (values, margin) and exception outcome | 0 |
| `regression_tool repin <repo> --reason <text> [--out-dir <dir>]` | write `library_v(N+1).txt` (default dir = repo pins dir) with reason and date | 0 written, 2 usage (no/empty reason), 3 target exists |
| `regression_tool selftest <repo> <scratch>` | perturbations (moved note, off-by-1e-6 pin, changed engine seed, dropped case, tampered pin copy in scratch) must each be detected | 0 all detected, 1 otherwise |

Output lines: `MISMATCH case=<c> field=<f> pinned=<p> got=<g>`, `CONTRAST <name> PASS|FAIL low=<v> high=<v> margin=<m> min=<min>`, `EXCEPTION <name> PASS|FAIL ...`, final `regression: OK cases=<n> contrasts=<n> exceptions=<n> version=<N>`.
