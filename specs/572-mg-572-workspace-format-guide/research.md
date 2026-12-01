# Research: MG-572 Workspace format guide

No new external source is needed: every documented behaviour comes from the product's own contracts and tests, whose
primary sources are already registered (S360..S377 storage ADR, S700..S705 backup and restore, S770..S773 migration and
archive, S874 portable history). The agent's range S950..S959 stays unused for this feature.

## Decision 1: verify command-line examples with docs.check

- Decision: `mg-verify` blocks in the guide, run by `scripts/docs_check.py`, which accepts `--ws EXE` and allows
  `midigenesis_ws` as a product tool. Generated ids and times are matched with `...`.
- Rationale: reuses the MG-300 mechanism (fresh scratch folder per block, exit codes, in-order output) that already runs
  after every merge; no second example runner.
- Alternatives: committed transcript fixtures (drift silently from the binary); a separate runner (duplicated logic).

## Decision 2: studio-only steps cite tests

- Decision: backup, restore, archive import/export and migration safety have no command-line verbs; the guide cites the
  registered tests (`test_workspace_backup`, `test_workspace_restore`, `test_workspace_archive`,
  `core.workspace_archive_import_standalone`, `test_workspace_migration`, ...) and the checker verifies each cited name
  is registered (from `ctest --show-only=json-v1`).
- Rationale: acceptance says "verified by CLI/tests"; adding CLI verbs is out of scope (non-goal).
- Alternatives: drive the studio offscreen from the checker (slow, duplicates the tests).

## Decision 3: schema facts from the migration files

- Decision: the checker parses `CREATE TABLE`, `ALTER TABLE ... ADD COLUMN` and `PRAGMA user_version` from each
  `src/workspace/schema/NNNN_*.sql`, and compares with a guide table whose rows are `| NNNN | `file` | tables |`.
- Rationale: the files are the pinned authority (hashes pinned in schema.cpp); no build needed.

## Decision 4: menu names

- Decision: menu paths are written as `Menu > Item` in bold or plain text; the checker extracts every `X > Y[ > Z]`
  path whose first element is a menu-bar title of the inventory and requires it in the keyboard map's Command column
  (which is compared with the live window by `test_keyboard_action_map`) or as an inventory action text.
- Rationale: the keyboard map is the reviewed, test-backed command list for both shells.
