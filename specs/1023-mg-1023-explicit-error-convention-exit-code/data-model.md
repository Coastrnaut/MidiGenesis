# Data model: MG-1023

## Error (existing `mg::Error`)

| Field | Type | Rule |
|---|---|---|
| code | string | `<family>.<detail>`; for helper errors one of the registered codes |
| message | string | names the path or field; never a secret; context appended as `<message>: <context>` |

## Error family (new, registry)

| Family | Codes (append-only) |
|---|---|
| io | io.not_found, io.too_large, io.read, io.write, io.rename |
| json | json.duplicate_key, json.int_range, json.utf8 |
| proc | proc.start, proc.timeout, proc.output_cap |

Validation: code matches `[a-z][a-z0-9_]*\.[a-z][a-z0-9_]*`; first segment is a registered family; unique.
`json.duplicate_key` is already emitted by src/core/json.cpp; the string is unchanged.

## Exit-code row (new canonical table)

| code | key |
|---|---|
| 0 | ok |
| 1 | internal |
| 2 | usage |
| 3 | io |
| 4 | parse |
| 5 | validation |
| 6 | export |
| 7 | refused |
| 8 | consent_required |
| 9 | budget |
| 10 | provider_failure |

Aliases: MGL `Generation` (6) = `export`; evidence `done` wording for 0 = `ok`.

## Repository-checker table (separate, documented)

| code | key | reason |
|---|---|---|
| 0 | ok | no defects |
| 1 | defects | a check found defects (CTest relies on this) |
| 2 | error | usage or input error |

## Subset tables checked

| Table | Where | How |
|---|---|---|
| studio ExitCode enum | src/cli/studio_core.h | initialised from canonical constants |
| studio exitTable/legacy/workspace rows | src/cli/studio_core.cpp | unit test |
| workspace CLI constants | src/cli_ws/ws_cli.h | static_assert |
| parameter parser constants | src/cli/param_parse.h | static_assert |
| MGL CliExit | include/midigenesis/mgl/exit_codes.h | static_assert + unit test |
| evidence constants | tools/evidence/cli.h | static_assert |
| repo_check constants | tools/repo_check/repo_check.h | static_assert against the separate table |
