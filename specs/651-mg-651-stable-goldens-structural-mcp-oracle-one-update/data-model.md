# Data model (MG-651)

## Tool catalogue golden (`tests/fixtures/mcp/interop/tools.catalog.txt`)
- One line per tool: `<name> <digest>`; `name` = tool `name`; `digest` = 64 hex; sorted by name (byte order); LF endings;
  no header. Uniqueness: a name appears once.

## Structural session golden (`*.expected.jsonl`)
- One line per response, same order as stdout. Tokens: `@VERSION@`, `@MODEL_REF_SHA@`, `@SCHEMA_SHA@`; a `tools/list`
  reply carries `"tools":"@TOOLS@"`.

## Pin manifest (`tests/fixtures/pins-manifest.json`)
- `schema` = `mg.pins.manifest/1`; `hash_pattern`; `roots`; `rules[]` {`glob`, `class`, `property_check`?, `why`};
  `files[]` {`path`, `class` in determinism|behaviour|input, `count` >= 1 (enforced for determinism and input, informational for behaviour), `values` (determinism: sorted unique list),
  `property_check` (behaviour: {`test`, `what`}), `why`}.
- Validation: see FR-009/FR-010. Transition: a determinism file may only gain values; a new version is a new file or a
  new value with the old one kept.

## Diff report (`out/goldens-report.json`, evidence copy)
- `schema` = `mg.goldens.report/1`; `reason`; `revision` (git HEAD); `classes[]`; `files[]` {`path`, `old_sha256`
  (null when new), `new_sha256`, `changed_lines`, `tools_added[]`, `tools_removed[]`, `tools_changed[]`};
  `changed_files`.

## Re-pin event
- (commit, path) where the commit has one parent, path status M, path in fixture class. Cause: `product` | `trailer` |
  `reason` | none (violation).
