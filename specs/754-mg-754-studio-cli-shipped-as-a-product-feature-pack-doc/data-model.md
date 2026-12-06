# Data Model: Studio CLI pack reference (MG-754)

- **Catalog** (from `studio --help --json`, `result`): schema `mg.studio.catalog/1`, version {major, minor},
  command_count, host {program, persistent_store}, exit_codes [{code, key, meaning}], commands [Command].
- **Command**: id (words, e.g. `lab rank`), group, summary, side_effect, needs {base_revision, budget, consent,
  persistent_store}, output_schema (JSON schema; its top-level `properties` names are the answer fields),
  exit_codes [{code, key}].
- **Reference** (cli.md): title; generated-by line; links to the guide (docs/cli/README.md#start-here) and the command
  catalog (docs/lab/reference/cli/command-catalog.md); envelope paragraph (`mg.studio.cli/1`: schema, command, ok,
  dry_run, revision, content_hash, result, warnings, error {code, message}); exit-class table; `## Commands` with one
  `### studio <id>` section per command in table order (purpose, side effect, needs, answer fields, exit classes).
  The command set of a reference is the set of `### studio <id>` headings.
- **Used command**: {command id, source} where source is `registry:<entry id>` or `<script path>:<line>`.
- **Check result** (stdout JSON, schema `midigenesis.r6.cli_reference.v1`): outcome (`complete` | `defects`), commands,
  used, catalog_driven, help_only, defects [{kind: undocumented|unknown|not_in_table|missing|stale|nondeterministic|plant_missed, detail}].
