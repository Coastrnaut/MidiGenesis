# Contract: CLI dry run (MG-1216)

`mg_real_run fullsong|aisong --backend cli --dry-run yes ...` exit 0 accepted, 2 usage, 3 refused (preflight, flags,
or a dry run that sent). Stdout: `backend: cli`, the preflight line, one line per cell, `run worst_estimate_usd X`,
`verdict: accepted|refused`. File: `<out>/dry-run.json` (fields in data-model.md). Nothing else is written.
