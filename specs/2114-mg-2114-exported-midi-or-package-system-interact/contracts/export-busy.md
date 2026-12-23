# Contract: concurrent studio folder exports

Commands: `studio export`, `studio album export`, `studio album export-lanes` (with `--out DIR`).
- One export per folder at a time on the machine; another gets exit 7, error code `studio.output.busy`, message "another export
  is writing to this folder; nothing was written", and writes nothing.
- Without `--overwrite`, a file that appears at a planned name before it is placed gives exit 7 `studio.output.exists`.
- `--dry-run` takes no guard. Exports into other folders are not affected.
