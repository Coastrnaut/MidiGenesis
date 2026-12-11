# MG-1200 planted failures (catalog part, T023)

| test | mutation | result |
|---|---|---|
| cli.r6_studio_catalog_sufficiency | `jobs.front().want += 1` before the catalog-order judging (the first example expects the wrong exit) | Failed: "FAIL good [info example on midigenesis_ws.exe exit 0 want 1]", "FAIL exRun > 0 && exOk == exRun", "sufficiency (2 failures)"; reverted |

Run 2026-12-11 ~18:20 EST on 13f3b8d40, Release, through the test token (gate at 7b4afbfc4 on the machine). Details in
catalog-notes.md. The journal and census planted runs are recorded in their own evidence files.
