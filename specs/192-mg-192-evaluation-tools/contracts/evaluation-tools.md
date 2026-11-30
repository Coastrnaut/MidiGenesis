# Contract: MG-192 evaluation tools

| tool | class | capabilities |
|---|---|---|
| `evaluate.gate` | read_only | score.read |
| `evaluate.metrics` | read_only | score.read |
| `evaluate.diagnose` | read_only | score.read |
| `evaluate.compare` | read_only | score.read |
| `evaluate.uncertainty` | read_only | score.read |

## Guarantees

1. No session change; deterministic; results <= 256 KiB.
2. Measuring tools refuse a score with structural validation errors (`mcp.evaluate.invalid_score`) and return no figures.
3. Every measuring result carries `assessment.aesthetic_judgement = false` and the fixed statement; unknown metrics have no `value`.
4. No description or result contains quality wording (good, better, best, pleasing, beautiful, excellent, high quality).
5. Values, localizations, differences, dominance and sweeps are those of the MG-257..MG-276 analysis library, unchanged.

## Errors

`mcp.workspace.*`, `mcp.inspect.not_open|candidate_mismatch`, `mcp.evaluate.invalid_score`, `mcp.evaluate.unknown_metric`,
`mcp.evaluate.bad_objective`, `localization.unknown_metric|unsupported_family|bad_options`, `calibration.bad_options`.
