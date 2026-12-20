# Contract: docs-check host tags (MG-1856)

`mg_repo_check docs-check --midigenesis EXE [--mcp EXE] [--ws EXE] [--host windows|linux|macos] [--scope commands]
[--only examples,counts,generated,models,links,hosts]`

- Defects: `HOST <file>:<line> ...`, `UNVERIFIED <file>:<line> ...`, `USAGE <file>:<line> ...`, `NETWORK <file>:<line> ...`.
- `--scope commands` summary: `documented commands: B blocks/C commands run on HOST, O blocks for other hosts; D defects`.
- Default summary (docs.check) unchanged in form.
- Test `docs.documented_commands_run`: PASS_REGULAR_EXPRESSION
  `documented commands: [1-9][0-9]* blocks/[0-9]+ commands run on [a-z]+, [0-9]+ blocks for other hosts; 0 defects`.
- `docs.check_negative` prints `docs check selftest: all N defects detected` with the four new classes planted.
