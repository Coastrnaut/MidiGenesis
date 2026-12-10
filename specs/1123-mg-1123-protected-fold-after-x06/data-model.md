# Data model: MG-1123

- **Locator row**: `| path | commit (40 hex) | blob (40 hex) | sha256 (64 hex) | new home |` under `## Locator table`; path unique across all tables; valid when the blob at `commit:path` exists, its id equals `blob` and its bytes hash to `sha256`.
- **Wave list**: one path per line, header `# wave <n> <area>`; every path is an R04, R08 or R09 row of count record 1 that is not a registration path; no path containing `holdout`.
- **Approval entry** (implement notes): path, owner's words verbatim, time (EST), session.
- **Licence block**: `<!-- BEGIN LICENSE TEXT <name> sha256=<hex> -->`, the exact LF bytes, `<!-- END LICENSE TEXT <name> -->`; names `GFDL-1.3.txt`, `LGPL-3.0.txt`.
