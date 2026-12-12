# Contract: `studio analyze seeds` (MG-667, R6-005)

Command family `mg.studio.cli/1` (R6-061, docs/lab/reference/cli/studio-cli.md). Offline, writes nothing, 0 USD.

## Invocation

```text
midigenesis_ws studio analyze seeds --spec PLAN.mgl|PLAN.json --n N [--json] [--clock UTC --seed S] [--dry-run]
midigenesis_studio_core studio analyze seeds --spec PLAN.mgl|PLAN.json --n N [--json] [--clock UTC --seed S]
```

- `--spec FILE` (required): an MGL plan, realised with the MGL compile seed s for s = 1..N. When neither `--project` nor
  `--input` is given, the spec also opens the envelope song (seed `--seed`, default 1), so `revision` and `content_hash`
  are that realisation's. Request form: `{"command":"analyze seeds","params":{"spec":"PLAN.mgl","n":"5"}}` (`n` as a
  decimal string). The catalog record (MG-684, `studio analyze seeds --help --json`) holds the closed params schema
  (`spec`, `n` required; `branch` optional); params outside it are refused with `studio.usage.params` (exit 2) before
  anything opens.
- `--n N` (required): decimal integer 1..100.

## Result (`result` of the envelope; keys sorted by the canonical JSON writer)

| key | type | meaning |
|---|---|---|
| `schema` | string | `mg.analyze_seeds.v1` |
| `interpretation` | string | `diagnostic, not quality` |
| `spec` | object | `{file: <last path component>, sha256: <hex of the spec bytes>}` (never a directory) |
| `seeds` | int[] | `[1, ..., N]` |
| `realisations` | object[] | `{seed, score_hash}` per seed |
| `bootstrap` | object | `{seed: 20261203, resamples: 10000, level: 0.95, quantile: "type7", statistic: "mean"}` |
| `registry_size` | int | registered metric ids at run time |
| `metric_count` | int | rows in `metrics`; equals `registry_size` |
| `metrics` | object[] | registry order: `{id, family, kind, known, unknown, unknown_all, mean, sd, ci_low, ci_high}` |

Per-metric rules: statistics over the normalized value (0..1) of known seeds only; `mean` null when `known` = 0;
`sd` (sample, n-1), `ci_low`, `ci_high` null when `known` < 2; `unknown_all` true when `known` = 0. An unknown value is
never reported or aggregated as 0. Same arguments give byte-identical `result`; with `--clock` and `--seed` the whole
envelope is byte-identical and both hosts print the same bytes. The statistics are data, not verdicts: a completed run exits 0
whatever the values are; only the errors below change the exit code.

## Errors (exit codes of the R6-061 table; no new code)

| condition | error code | exit |
|---|---|---|
| `--spec` or `--n` missing, an unknown parameter, `n` longer than 3 characters or not a string | `studio.usage.params` (catalog schema) | 2 |
| `--n` not a decimal integer or outside 1..100 | `studio.usage.n` | 2 |
| spec not `.mgl`/`.json` (e.g. `.mid`, `.mgproj`) | `studio.usage.spec_format` (or `studio.usage.input_format` from the song opener) | 2 |
| spec unreadable | `ws.import.read` | 3 |
| plan has errors / does not compile | `ws.import.plan` | 5 |
| realised score fails workspace validation | `ws.envelope.*` | 5 |

On an error no statistics are printed (`ok: false`, `error` only).

## Engine (mg_core)

The same numbers come from the Qt-free engine `registry_report` (analysis): one registry-wide report per song and the
seed-variance aggregation. The legacy `midigenesis analyze --all` takes its metric entries from that engine (output
unchanged); R6-069 exposes the engine as `studio analyze --all`.
