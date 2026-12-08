# Data model: MG-981

## Entry fixture manifest (`tests/r6/eNN/fixtures/MANIFEST.json`, schema `mg.r7.entry_fixtures/1`)

| Field | Type | Rule |
|---|---|---|
| `schema` | string | `mg.r7.entry_fixtures/1` |
| `entry` | string | `E10`, `E60`, `E14`, `E15` or `E26` |
| `files[]` | array | one row per committed fixture file, sorted by path |
| `files[].path` | string | repository-relative, under `tests/r6/eNN/fixtures/`; never names the holdout, its backup or the sealed briefs |
| `files[].sha256` | hex | must equal the file bytes (checked by the converted test and by MG-975 regeneration) |
| `files[].class` | enum | `D`, `S`, `P` or `I` (never registered); `I` only with a row in `tests/r6/r7/no-peek-intermediates.json` |
| `files[].origin` | object | `{kind: "regenerated", registry_key}` or `{kind: "planted", variant, replaces}` (`variant` from the MG-975 mapping; `replaces` = old Sim keyword or old planted file) or `{kind: "override"}` |
| `files[].old_line` | int or null | the old test line the fixture serves |
| `files[].source` | string or null | for class D/S: the input file or seed the capture used (D song path, or `seed:<n>` not on any registered seed list) |

Validation: unknown fields refused; a path outside the entry folder refused; a duplicate path refused; a manifest row
without its file, or a fixture file without a row, fails the converted test.

## Recorded run folder (`fixtures/recorded/<case>/`)

The MG-909/MG-975 layout: `recorded/index.jsonl` (run id, call number, path, sha256, argv, exit), `call-NNNN.json`,
`steps.json` (`mg.entry.steps/1` with the entry additions of its contract), the run manifest. A planted case differs from
its base case in exactly the variant it realises.

## Override file (`fixtures/overrides/<case>.json`)

A JSON object of constant name to value, the `--test-overrides FILE` format of the shared M1 contract
(specs/930-mg-930-migrate-e02-to-cli/research.md on `feat/mg-930-934-migration-wave1`); only constants that
`entry describe` lists as overridable; used with `--mode dry` (test mode) only; registered mode refuses it (exit 7).

## Case log line (evidence)

`<case id> | old=<pass|fail|not_run> | new=<pass|fail|not_run> | kind=<baseline|mutation>` (MG-966 driver).

## Assertion map (evidence)

MG-966 format; header adds `planted: <n>` and `subject:` (entry command, runner, residual file); row kinds `exact`,
`equivalent` (with the difference stated in the row), `unneeded` (MG-975 extension, with the reason).

## State

A fixture is `pinned` (manifest row and registry row agree) -> `stale` (regeneration differs; the test fails) ->
`pinned` again only through a commit that updates the file, its manifest sha256 and registry row together.
