# CLI contract: MG-853 subcommands of mg_repo_check

Exit codes: 0 pass, 1 defects, 2 missing input / usage / missing tool, 3 jobs pending (driver protocol only).
Common options: `--root DIR` (repository root), `--work DIR --round N` (job protocol; given by the driver).

| Subcommand | Options | Pass line | Failure lines |
|---|---|---|---|
| `docs-check` | `--midigenesis EXE` (required) `[--mcp EXE] [--metric-tool EXE [--program NAME]] [--ws EXE] [--only LIST] [--write-samples] [--self-test]` | `docs check: B blocks/C commands verified, N count markers, G generated pages, S samples, L links; 0 defects` / `docs check selftest: all N defects detected` | `<CLASS> <file>:<line> <detail>` with CLASS in DRIFT, EXIT, FOREIGN, COUNT, COUNT-KIND, GENERATED, MODEL, LINK, ANCHOR, SAMPLE; `docs check: tool not found: X`; `docs check: unknown section(s) ...` |
| `mgl-grammar-doc` | `[--midigenesis EXE] [--self-test]` | `mgl grammar doc: OK keywords=K examples=E validated=V` / `mgl grammar doc selftest: all N defects detected` | `ERROR G<n> ...`, `mgl grammar doc: FAILED ...`, `mgl grammar doc: cannot read input: ...` |
| `release-docs` | `[--self-test]` | `release docs: OK (N Qt modules match the build, 5 owner decisions, owner-only checks separated, README accurate, no publication claim)` / `release docs selftest: all N defects detected` | `ERROR <QT|OD|OWN|CLM|RDM|PRV> ...`, `release docs: N violation(s)`, `release docs: missing input X` |
| `online-offer-docs` | none | `online offer docs: OK (F files, S statements, 0 outdated claims)` | `FAIL: <file>: ...`, `online offer docs: FAILED (N problems)` |

CMake driver: `cmake -DMG_RC_EXE=... -DMG_RC_CHECK=... -DMG_RC_ROOT=... -DMG_RC_WORK=... -DMG_RC_ARGC=n -DMG_RC_ARG0=...
-P tests/repo_check/drivers/r6-277-jobs.cmake`.
