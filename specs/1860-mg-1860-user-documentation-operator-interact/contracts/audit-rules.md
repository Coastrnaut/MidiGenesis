# Contract: studio action audit rules (MG-1860 additions)

`mg_repo_check studio-action-audit --root DIR --inputs DIR [--write | --rows]` (contract of MG-694 otherwise unchanged).

- `AUDIT unknown_command <section> <row>: studio command '<c>' is not in the studio catalog` (existing): a row marked
  studio names a command the catalog does not list. Exit 1.
- `AUDIT planned_passed <section> <row>: '<MG id>' has passed; mark the row studio with its command or name the open
  feature` (new): a planned value in a row names a feature whose ledger state is `pass`. Exit 1.
- `AUDIT planned_passed planned_commands <words>: '<MG id>' has passed ...` (new): the same for a planned_commands entry.
- Summary line unchanged: `studio action audit: N rows (...), V violations, U unmapped, D defects`.

Acceptance test `backlog.cap_0342.ac01_cover_remaining_studio_action_headle` passes on `cap_0342 ac01: OK` printed by
`tests/cli/studio/audit/cap_0342_ac01.cmake` after: the real audit exits 0 with 0 defects; the planted copy exits 1 and
prints one `unknown_command` and one `planned_passed` line.
