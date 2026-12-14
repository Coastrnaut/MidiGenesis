# Quickstart: MG-3572

1. Build `midigenesis_studio_core` (agent-ninja-release) once the integration lane has registered `addChartCommands`.
2. Write a manifest with the header of contracts/chart-parity-cli.md and one row per song.
3. `studio chart parity manifest.tsv --out parity.tsv --json` → outcome `match` when every row matched; open parity.tsv for causes.
4. Core check (full test run only): `ctest -R ^core\.chart_parity$`.
