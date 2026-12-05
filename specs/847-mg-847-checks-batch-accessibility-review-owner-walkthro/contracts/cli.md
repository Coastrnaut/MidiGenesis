# CLI contract: MG-847 subcommands

All: exit 0 OK, 1 defects or failed planted case, 2 unreadable input or usage error. `--root DIR` defaults to the
repository root found from the current folder.

| Command | Output on success | Replaces |
|---|---|---|
| `mg_repo_check accessibility-review [--root DIR]` | `accessibility review: OK (8 scripts, N expected announcements, L limitations, R records)` | `python -I scripts/accessibility_review_check.py` |
| `mg_repo_check accessibility-review --self-test` | `accessibility review selftest: all 16 defects detected` | `... --self-test` |
| `mg_repo_check owner-walkthrough [--root DIR]` | `owner_walkthrough_check: OK (I items, F feedback entries)` | `python -I scripts/owner_walkthrough_check.py` |
| `mg_repo_check owner-walkthrough --self-test` | `owner_walkthrough_check self-test: OK (15 planted defects detected)` | `... --self-test` |
| `mg_repo_check screenshot-inventory check [--manifest PATH] [--feature MG-302\|MG-609]` | `screenshot_inventory: OK (...)` | `screenshot_inventory.py check` |
| `mg_repo_check screenshot-inventory build --raw DIR --evidence DIR [--feature F] [--budget-bytes N]` | `built <F> manifest: ...` | `screenshot_inventory.py build` |
| `mg_repo_check screenshot-inventory plan-check --plan PATH` | `screenshot plan: OK ...` | `screenshot_inventory.py plan-check` |
| `mg_repo_check screenshot-inventory self-test` | `screenshot_inventory selftest: all 11 defects detected` | `screenshot_inventory.py self-test` |
| `cmake -DMODE=plan-run -DTOOL=<mg_studio_tests> -DREPO_CHECK=<mg_repo_check> -DROOT=<src> -DOUT=<dir> -P tests/repo_check/r6-271/screenshot_driver.cmake` | `screenshot plan: OK ...` | `screenshot_inventory.py plan-run` |
| `cmake -DMODE=capture -DTOOL=... -DRAW=<dir> [-DTIMEOUT=900] -DROOT=<src> -P .../screenshot_driver.cmake` | `capture exit=<rc> registry_restored=[]` | `screenshot_inventory.py capture` (manual, never a CTest) |

Defect lines are those of the old scripts (`ERROR <file>: ...`, `ERROR <feature>: ...`, `ERROR <text>`).
