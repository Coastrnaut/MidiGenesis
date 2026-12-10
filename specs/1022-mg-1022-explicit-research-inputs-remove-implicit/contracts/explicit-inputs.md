# Contract: explicit research inputs (MG-1022)

| Command | Option | What (refusal text) | Old implicit default |
|---------|--------|--------------------|----------------------|
| corpus attributes | `--tuning-prompts FILE` | tuning prompt set | docs/lab/engineering/protocol/prompts/tuning.json |
| corpus attributes | `--holdout-prompts FILE` | holdout prompt set | docs/lab/engineering/protocol/prompts/holdout.json |
| corpus attributes | `--preregistration FILE` | preregistration record | docs/lab/engineering/protocol/preregistration-v1.json |
| corpus holdout-verify | `--evidence-build FILE` | evidence build record | docs/lab/engineering/rounds/round6/evidence-build.json |
| corpus taxonomy | `--p1 FILE\|none` | P1 results file | docs/lab/p1/RESULTS.md |
| stats power (`--entry` form) | `--experiments FILE` | experiments table | docs/lab/round6/experiments-r6.md |
| theory fixtures check | `--definitions FILE` | frozen theory definitions | docs/lab/engineering/rounds/round6/contracts/theory-definitions.md |
| theory fixtures write-manifest | `--definitions FILE` | frozen theory definitions | same |
| theory fixtures check-definitions | `--definitions FILE` | frozen theory definitions | same (added 2026-12-10, spec Clarifications) |

Refusal: code `studio.usage.input_missing`, exit 2, message `missing input --<option> (<what>)`, one line per missing
option in table order, before any file is opened; no output file. The sidecar `source_file` fields written by corpus
attributes keep the root-relative path of the given file (unchanged bytes when the caller passes the old path).
`theory fixtures` keeps the pinned version 1 definitions digest; `generate` is unchanged (its `--definitions` stays
optional); `check-definitions` takes the required `--definitions` like check and write-manifest.
