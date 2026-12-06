# Contract: studio validity commands (mg.studio.cli/1)

```
midigenesis_ws studio validity metamorphic [--metrics ID,..|all] [--relation KEY,..|all] [--component metric|canary]
                                           [--cases 1..10000] [--seed N] [--out DIR [--overwrite]] [--dry-run] --json
midigenesis_ws studio validity levels  (--input FILE|--project DIR) [--construct NAME,..|all] [--levels L,..]
                                       [--metrics ID,..|all] [--seed N] --json
midigenesis_ws studio validity matrix  (--input FILE|--project DIR) [--metrics ID,..|all] --json
```

Request form: `{"command": "validity metamorphic", "params": {"metrics": "a,b", "relation": "transpose", "cases": "20"}}`
(param values are the option strings, as the word form passes them).

Exit codes (R6-061 table): 0 completed (`result.outcome` pass|violations|incomplete), 2 `studio.usage.*`
(metric, relation, component, construct, level, cases, song, option), 3 unreadable input or missing `--out` folder,
4 unparsable request envelope, 5 a song plan with errors (`ws.import.plan`, existing mapping), 7 output file exists without `--overwrite` or inside the project.

Counterexample files: `<metric>__<relation>.{mgl,mid,json}` with `:` in the relation written `_`.
Defaults: metrics all non-audio, relation all keys (canary: transpose), component metric, cases 100, seed 20261203.
