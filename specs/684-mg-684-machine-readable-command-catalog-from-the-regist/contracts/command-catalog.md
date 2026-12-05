# Contract: studio command catalog (MG-684, R6-062)

## Invocation
- `midigenesis_ws studio --help --json`, `midigenesis_studio_core studio --help --json`: exit 0, stdout = one
  `mg.studio.cli/1` envelope: `{"schema":"mg.studio.cli/1","command":"help","ok":true,"result":<catalog>,
  "revision":null,"content_hash":null,"warnings":[],"dry_run":false}`. No song is opened; `--project`/`--input` ignored.
- `studio <words> --help --json`: catalog restricted to entries whose words start with `<words>`, else the single entry
  that `<words>` names; neither -> envelope ok false, error `studio.usage.unknown_command`, exit 2.
- `studio --help` (no `--json`): unchanged plain-text usage, exit 0.

## Catalog document
See data-model.md; JSON Schema: docs/cli/schema/studio-catalog.schema.json.

## Parameter validation
- Every command whose entry has a `params_schema` validates its params object before anything else runs (after request
  parsing): failure -> `studio.usage.params` (exit 2), message `params<pointer>: <issue>`; no song opened, nothing written.

## Exit codes
Only the R6-061 table (0-10). No new code. Verdicts stay in `result.outcome`.

## Generated page
`docs/cli/command-catalog.md`, regenerated with `mg_core_tests r6_studio_catalog_check docs docs/cli/command-catalog.md --write`;
`governance.r6_studio_catalog_docs` fails when stale; regeneration refuses a lower catalog minor.

## Coverage check output
One line per reference: `<source> <kind> <words>: registered | planned: R6-NNN[,R6-MMM] | DEFECT <reason>`; summary
`covers entries: <E> entries, <F> feature sections, <R> references, <P> planned, <D> defects`.

## Adding a command (later features)
In your own `studio_<group>.cpp`: build the `CommandRow`, set `row.catalog` (params, output, outcomes, sideEffect, needs,
examples), `r.add(row)`; then regenerate the page. A missing record fails `core.r6_studio_catalog_schema`.
