# CLI contract: mg_evidence kit (MG-1042)

All commands use the `mg.evidence.cli/1` envelope and exit codes 0 ok, 2 usage, 3 io, 5 validation. Every command
accepts `--trace-opens FILE`. Order of checks: usage, then each input file in argument order (size bound, encoding,
parse, schema), then cross-file rules; nothing is written before every check passes; outputs are written atomically
and an existing output is refused (`evidence.kit.exists`, exit 5).

No kit command grants, checks or records authorization: `requested_mode` and `requested_budget_usd` are requests that
MG-1043/MG-1078 compare with a separate authorization record.

## kit validate

`--definition FILE` (repeatable), `--operations FILE`, `--brief-sets FILE`.
`--describe` (alone) prints the reader's field table (`mg.kit.describe/1`: per object, field, type, required,
bounds and enumerations) and reads no input.
Result `mg.kit.validate/1`: `definitions` = list of `{id, definition_sha256, canonical}`, `operations_sha256`,
`brief_sets_sha256`, `tool_version`.

## kit migrate

`--registry FILE --entry ID --out FILE`. Writes the draft definition (`draft: true`, `migration` block). Result:
`{draft_sha256, legacy_entry, fields}`.

## kit map

`--registry FILE --entry ID --successor FILE --operations FILE --brief-sets FILE --differences FILE --out FILE
[--equivalence not_claimed|equivalent] [--signoff REF]`. The successor must validate. Writes
`mg.kit.successor/1`. Refusals: `legacy_unknown`, `differences_empty`, `equivalence_unsigned`.

## kit scaffold

`--id ID --operations FILE --brief-sets FILE --out FILE`. Writes a minimal definition (first two catalog operations
as arms `A` and `B`, first brief set, seed 1, offline_development, budget `0`) that `kit validate` accepts.

## Error codes (exit 5 unless noted)

`evidence.kit.missing_field`, `unknown_field`, `type`, `range`, `duplicate_id`, `duplicate_key`, `version_unknown`,
`operation_unknown`, `brief_set_unknown`, `path`, `mode_budget`, `too_large`, `encoding`, `draft`,
`equivalence_unsigned`, `legacy_unknown`, `differences_empty`, `exists`; usage errors `evidence.usage.argument`
(exit 2); unreadable file `evidence.io.read` (exit 3).
