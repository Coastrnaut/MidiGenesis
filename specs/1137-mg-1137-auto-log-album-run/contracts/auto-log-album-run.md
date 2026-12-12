# Contract: auto log --album-run (MG-1137)

| Call | Exit | Code / result |
|------|------|---------------|
| `auto log --project P --album-run N` (album run N exists) | 0 | `{run: N, album_run: true, records: [...], chain: {intact, first_bad, checked}}` |
| `auto log --album-run 99` (absent) | 5 | `orch.auto.run_unknown`, message names `auto-album/run-99` |
| `auto log --run 1 --album-run 1` / no selector | 2 | `studio.usage.run` |
| `auto log --album-run 0` | 2 | `studio.usage.run` |
| `auto log --album-run N --trace` (or `--trace-budget`, `--census-runs`) | 2 | `studio.usage.trace` |
| `auto log --run N ...` | as before | unchanged bytes |
| `auto album ...` | as before | result gains `run` (N of `auto-album/run-N`) |
