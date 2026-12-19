# Data Model: MG-3750

- **Usage block**: `usage:` line; the command's usage lines in general-usage order; the `exit codes:` line.
- **Edit result on stdout** (chart-write, chart-morph, chart-replace): the existing result object; with `--out`:
  no `source`, plus `out` (string, the path given). Indented by 2 spaces.
- **Line limit**: 4096 bytes per stdout line, the chart text excepted when no `--out` is given.
