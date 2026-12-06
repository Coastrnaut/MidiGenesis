# Contract: engine transposition exemptions (MG-884)

The engine suite `core.r6_mt_engines` (program `r6_mt_engines_check <verdicts.json> [--write]`) prints, before the
verdict lines and the summary, one line per exemption:

`exemption <engine> transpose_equivariant <kind> <bound text>: bound holds (<n> cases) - <reason>`

and fails (exit 1, `FAIL ...` lines) on any audit rule of data-model.md. Self-tests run in check mode: a planted
unexplained failure, a planted stale exemption and a planted bound violation (each kind) must each be refused.

Recorded row (only the seven exempt rows gain the key):

```json
{"component": "sa_beat_accents", "relation": "transpose_equivariant", "verdict": "fails", "...": "...",
 "exemption": {"reason": "...", "bound": "velocity in [30, 120]; onsets, durations, count and pitches exact",
               "bound_verdict": "holds", "bound_cases": 2}}
```

Rows of other engines and of `core.r6_mt_analyzers` / `core.r6_mt_export` are byte-identical to before.
