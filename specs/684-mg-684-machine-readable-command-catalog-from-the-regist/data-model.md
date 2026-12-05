# Data model: command catalog (MG-684)

## Catalog (`mg.studio.catalog/1`)
| Field | Type | Rule |
|-------|------|------|
| schema | string | `mg.studio.catalog/1` |
| version | object {major 1, minor int} | minor = number of command entries (deprecated included); never decreases |
| host | object {program string, persistent_store bool} | only host-specific block |
| exit_codes | array {code, key, meaning} | the full R6-061 table (0-10) |
| placeholders | array {name, meaning, setup?} | `{song}`, `{outdir}`, `{project}` (setup args for midigenesis_ws) |
| invalid_params | object {code, exit} | `studio.usage.params`, 2 |
| command_count | int | equals registration table size |
| commands | array of Command entry | registration order |

## Command entry
| Field | Type | Rule |
|-------|------|------|
| id | string | registered name (words joined by one space), unique |
| words, group | array, string | group = first word |
| summary | string | one line |
| params_schema | schema object or null | subset, closed object with bounds |
| output_schema | schema object or null | subset, describes envelope `result` |
| outcomes | array of string | `result.outcome` values; empty = no verdict |
| side_effect | string | read, propose, write or provider |
| needs | object {consent, budget, base_revision (none/optional/required), persistent_store} | |
| exit_codes | array {code, key, meaning} | subset of table, includes 0, 1, 2 |
| examples | array {args, exit, description} | >= 1; args start `studio <id words>`, contain `--json`; exit in exit_codes; placeholders declared |
| deprecated | string (optional) | deprecation note |
| complete | bool | false when any required field is missing or invalid |
| missing | array of string | names of missing/invalid fields |

## Command reference (coverage check)
| Field | Rule |
|-------|------|
| source | `E07` or `R6-061/plan` |
| kind | studio or legacy |
| words | expanded alternative |
| owners | Features line R6 ids, or the section id |
| class | registered, planned (pending owners), defect |
