# Contract: mg_repo_check subcommands of batch R6-268

Common: `mg_repo_check <sub> [--root DIR] [--files FILE] [--self-test] [args]`; exit 0 pass, 1 defects or failed
self-test, 2 usage or unreadable input. `--plant DIR` (test support) writes every planted case to `DIR/<case>/` with
`args.txt` (one argument per line) and `expect.txt` (exit code, then the expected line) and exits 0.

| Subcommand | Arguments | Output (unchanged from the script) | CTest |
|---|---|---|---|
| ux-gui-inventory | `[--json]` | `<kind:15> <name:40> <files>` lines, `ERROR <file>: ...`, `inventory: N named objects, E errors`; or `{"items": [...], "errors": [...]}` (indent 1) | via the two below |
| ux-capability | `[--map FILE] [--ia FILE]` | `ERROR <class> <object>: <reason>`, `MG-302 cross-check: ...`, `capability map: N mapped, M extracted, O orphans, S stale, D defects` | ux.capability_map, ux.capability_map_negative |
| ia-catalogue | `[--gui-inventory FILE] [--write-md]` | `ORPHAN <id>`, `DEFECT <rule> <id>: ...`, `ia catalogue: N items, M inventory ids covered, O orphans, D defects, R reachable today`; self-test adds `ia catalogue selftest: all N defects detected` | governance.ia_catalogue, governance.ia_catalogue_negative |
| ux-inventory | `check --live F [--live F]...` / `generate --live F...` / `screenshots --stage DIR...` / `build --live F --out-json F --out-md F` | `DRIFT ...`, `UNRESOLVED <id> (in <file>)`, `ORACLE ...`, `NOTE: ...`, `FAIL: N problem(s); ...`, `OK: inventory matches the live studio (...)`, `generated: ...`, `screenshots: ...`, `ERROR <message>` (exit 2) | ux.inventory_drift (via driver), ux.inventory_negative |

Driver: `cmake -DMODE=check|generate|screenshots -DTOOL=<mg_studio_tests> -DPROGRAM=ux_inventory -DREPO_CHECK=<exe>
-DROOT=<source> -DWORK=<dir> [-DPLATFORMS=windows] -P tests/repo_check/r6-268/ux_inventory_driver.cmake`.
