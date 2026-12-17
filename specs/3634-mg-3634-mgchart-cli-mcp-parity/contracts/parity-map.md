# Contract: CLI and MCP parity (MG-3634)

- Map: `mg.chart.cli_mcp_parity/1`, defined in `include/midigenesis/mcp/cli_parity.h`; rows in `src/mcp/cli_parity.cpp`.
- Native pairs: `chart-extract`/`chart.extract`, `chart-write`/`chart.write`, `chart-morph`/`chart.morph`,
  `midi-export FILE.mgchart`/`chart.export_midi`, `chart check --identity`/`chart.identity_check`, studio
  `chart check|analyze|format|from-score|patch` / `chart.check|analyze|format_preview|from_score|patch`.
- Review stdio pairs: `suggest`/`chart.suggest`, `experiment`/`chart.experiment`, `lifecycle`/`chart.experiment`,
  `chart_review.py`/`chart.review`, `deliver_review.py`/`chart.deliver`, `morph.py`/`morph`,
  `catalog_review.py`/`morph.opportunities`.
- CLI-only: `chart-patch-profile` (MG-3618), `revisions` (MG-3632).
- `chart.export_midi` arguments: `dialect`, `source` (inline chart text, at most 262144 bytes), optional `credit`;
  result: `midi_sha256`, base64 MIDI (at most 180000 bytes). Refusals: `chart.export.*`, `mcp.tool.invalid_arguments`,
  `mcp.tool.timeout`.
- CLI experiment commands: `midigenesis experiment status WORKSPACE` (exit 0; prints the run record),
  `experiment cancel WORKSPACE` (exit 0; exit 5 `monitor.cancel.not_running` for a finished run),
  `experiment resume PLAN --workspace DIR` (exit 5 `experiment.resume.nothing`), unknown folder exit 5
  `monitor.run.unknown`; `experiment PLAN --workspace DIR [--observations DIR]` with an `mg.experiment.controller/1` plan
  runs `lifecycle run`.
- Size cap: chart text over 262144 bytes: CLI exit 3; tool `mcp.tool.invalid_arguments`.
