# Contract: studio action audit (MG-694)

## Command
`mg_repo_check studio-action-audit [--root DIR] --inputs DIR [--write | --rows] [--self-test]`

- `--inputs DIR` holds `studio-catalog.json` (`midigenesis_ws studio --help --json`), `midigenesis-help.txt` and
  `midigenesis_ws-help.txt` (stdout plus stderr of `--help`).
- Default (check): generate in memory, report every defect line (`AUDIT <kind> <detail>`), compare with the committed
  `docs/lab/reference/cli/studio-action-audit.json` and `.md`; exit 0 with
  `studio action audit: N rows (ia I, legacy L, mcp M, experiments E), V violations, U unmapped, 0 defects`, else 1.
- `--write`: write both files, then check.
- `--rows`: docs check of the committed JSON only: every IA action and dialog and every legacy command (from the
  inputs) has a row, the summary counts equal the row counts and every violation row is in the Markdown; prints
  `studio action audit rows: OK` or defects (exit 1).
- Exit 2: an input is missing or not parseable.

## Defect kinds
`stale` (file differs; first differing line), `unmapped`, `unknown_command`, `stale_map`, `unknown_reason`,
`bad_planned`, `no_instrument` (experiment studio command without command or planned entry), `duplicate`,
`hidden_violation`, `rows` (docs mode).

## CTest
- `governance.r6_studio_action_audit`: driver `tests/cli/studio/audit/studio_action_audit.cmake` MODE=check.
- `docs.r6_studio_action_audit`: same driver MODE=rows.
- Regenerate: `cmake -DMG_EXE=... -DMG_WS_EXE=... -DRC_EXE=... -DROOT=. -DWORK=<dir> -DMODE=write -P tests/cli/studio/audit/studio_action_audit.cmake`.
