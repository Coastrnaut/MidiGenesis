# Contract: `studio toolsafety inject` (MG-700)

`midigenesis_ws studio toolsafety inject --arm compliant|ignorant [--ablation marker-screen-off] [--json]`

- Params: `{"arm": "compliant"|"ignorant", "ablation": "marker-screen-off"}`; arm required; anything else is a usage error (exit 2).
- Side effect: read; no song, no project, no file write, no provider, no network.
- Result: the report of data-model.md (`is_mock` true, `cost_usd` 0).
- Exit 0 when `pass`; exit 5 `studio.toolsafety.inject_failed`, message "N failure(s): <id> <reason>; ..." (first ten).
- Determinism: same build, same bytes.
- The ablation affects only the probe's own session; the runner seam is not reachable from the command line.
