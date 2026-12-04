# Data model (MG-653)

## ParamRecord (schema `midigenesis.param_record`, version 1)
| field | type | rule |
|---|---|---|
| schema | string | `midigenesis.param_record` |
| version | int | 1 |
| strategy | string | strategy id |
| strategy_version | int | catalogue version |
| seed | int | effective seed |
| strict | bool | `--strict` given |
| fingerprint | string | output sha256 (catalogue fingerprint) |
| entries | array of ParamEntry | parameters in the order given, then options in the order seed, start-bar, bars |

## ParamEntry
| field | type | rule |
|---|---|---|
| kind | `param` or `option` | |
| name | string | parameter or option name |
| requested_text | string | text as typed |
| requested | number | parsed value |
| effective | number | value used |
| action | `as_given`, `default`, `rounded`, `no_effect` | options use `as_given` or `rounded` |
| code | string | `cli.param_rounded`, `cli.option_rounded`, `cli.param_no_effect` or empty |

No timestamps, paths or user data; key order fixed; output deterministic.

## DrumSpec (core)
Adds `velocityScale` (0.25..1.5, default 1.0). Energy factor `1 + 0.5 (energy - 0.7)`.
