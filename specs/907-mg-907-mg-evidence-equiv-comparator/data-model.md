# Data model: `mg_evidence equiv` (MG-907)

## Comparison (`mg.evidence.equiv.compare/1`)

| field | type | rule |
|---|---|---|
| schema | string | `mg.evidence.equiv.compare/1` |
| class | `D`, `S`, `P` or `I` | from `--class`, default `D` |
| folders | {old, new} | as given on the command line (relative when given relative) |
| verdict | `identical`, `within_tolerance`, `different` or `not_reproduced` | the worst per-file verdict |
| counts | {identical, within_tolerance, different, not_reproduced} | over fields; zero counts written |
| files | list of {path, verdict, fields_compared, first_difference or null} | sorted by path (byte order) |
| first_difference | {file, path, old, new, cause} | path `$.a[0].b`; cause one of float_order, library_unspecified, toolchain_version, input_drift, unexplained, missing, type, parse |
| excluded | list of strings | sorted, unique: the field names that were excluded and actually seen |
| tolerances | {ratio: 1e-09, log_exp: 1e-07, statistic_factor: 10} | constants |

## Export manifest (`mg.evidence.export/1`)

| field | type | rule |
|---|---|---|
| schema | string | `mg.evidence.export/1` |
| rev | string | full 40-character commit |
| paths | list of strings | the requested paths, default `["scripts/experiments"]` |
| files | list of {path, size, sha256} | path relative to the repository root, sorted by path |

## Run record (`mg.evidence.equiv.run/1`)

| field | type | rule |
|---|---|---|
| schema, entry, old_rev, new_commit, class | strings | entry `Exx`; commits are full |
| inputs | list of {path, sha256} | `--input` files relative to the root |
| seeds | list of ints or null | |
| sides | {old, new}: {argv, exit, run} | argv anchored (`<checkout>`, `<work>`, `<bin>`) |
| excluded | list | defaults plus `--exclude` |
| comparison | Comparison | as above |
| environment | {python, dirty_tree, seed_list_source} | the only block that may hold absolute paths |

## Causes file (`mg.evidence.equiv.causes/1`)

causes: a list of {file, path, cause, note}. cause is one of library_unspecified, toolchain_version or input_drift.

## State: `equiv run`

refusals → export → worktrees → runners → songs copy → compare → worktrees removed → record. A failure after the
worktrees were added still removes them; the record notes the failing step.
