# Data Model: MG-902

## AdjustParams (closed; `--params` merged with `--data FILE`)

| field | form | rule |
|---|---|---|
| registry | registry | string path of a JSON object file {families: {...}} |
| p_file | registry | string path of a JSON object file {key: number or null} (exactly one of p_file, p_map) |
| p_map | registry | the same object inline |
| p | list | list of numbers or null |
| correction | list | holm or bh |
| ids | list | list of strings, same length as p (default: integer indices) |
| alpha | list (holm) | number in (0, 1), default 0.05 |
| q | list (bh) | number in (0, 1), default 0.05 |

Registry family: `kind` confirmatory|exploratory, `correction` string, confirmatory `members` list of strings and
optional `alpha` in (0, 1); exploratory `member_prefix` string and optional `q` in (0, 1). Other keys are ignored.

## AdjustResult (mg.stats.adjust/1)

`schema`, `form` (registry|list), and `families` {id: {kind, correction, rows}} or `rows`; row = {id, p, run,
adjusted_p, rejected}.

## BootstrapParams (closed)

| field | rule |
|---|---|
| method | percentile, cluster, bca |
| units | list of finite numbers (percentile, bca) |
| clusters | list of lists of finite numbers (cluster, bca) |
| statistic | mean or median, default mean |
| effect | string, default "statistic" |
| resamples | integer >= 1, default 10000 |
| seed | integer >= 0, default 20261203 |
| level | number in (0, 1), default 0.95 |

## BootstrapResult (mg.stats.bootstrap/1)

`schema`, `method`, `statistic`, `row` (stats.py effect row), `overrides` ({BOOTSTRAP_RESAMPLES|BOOTSTRAP_SEED:
{registered, given}}).
