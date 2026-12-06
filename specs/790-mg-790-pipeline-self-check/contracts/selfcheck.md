# Contract: evidence.py selfcheck

```
python -I scripts/experiments/evidence.py selfcheck <run-dir> [--phase pre|post|all] (--bin-root DIR | --dev-bin DIR) [--root DIR] [--registry FILE]
```

`--phase` defaults to `all`; `post` needs no binaries. Writes `<run-dir>/selfcheck.json` (and `selfcheck-probe.json`
when the probe ran) and prints selfcheck.json.

| Exit | Meaning |
|---|---|
| 0 | the check ran; verdict in `outcome` (`pass`, `selfcheck_failed`) |
| 2 | usage: bad phase, no binaries for a phase that needs them, both binary options |
| 3 | io: run folder missing or not a folder |
| 5 | validation: malformed registry |

Hidden test-only option: `--test-probe-cmd JSON` (the probe command as a JSON list).

`run-all` runs `pre` before any entry (on failure nothing runs and the summary outcome is `selfcheck_failed`) and
`post` before writing the summary (on failure the summary outcome is `selfcheck_failed`).
