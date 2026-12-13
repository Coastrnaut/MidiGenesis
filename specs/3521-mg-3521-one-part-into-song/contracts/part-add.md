# Contract: `studio part add`

`studio part add --role ROLE [--name TEXT] [--engine ID] [--section LABEL ...] [--seed N] [--input FILE | --project DIR] [--base-revision ID | --dry-run]`

- Answer: `proposal` (`id`, `candidate_branch`, `candidate_hash`), `base_revision`, `track`, `name`, `role`, `engine`, `seed`, `notes`, `left_out_for_locks`, `sections` (those that got notes).
- Warnings: a shared channel; a section that the usual replacement engine wrote.
- Exit 2: no base revision without `--dry-run`. Exit 5 (`studio.validation.part`): unknown role, engine or section (with the valid ones), a name that is taken, no note written. Stale version or locks that cannot
  be read: exit 7.
- The song does not change. `studio proposals accept` takes the part over.
- `--section` means every section with that name. The sound is that of the first part in the song that has the role.
