# CLI contract: MG-857

Exit codes (all subcommands): 0 passed/clean, 1 defects/violation/stale, 2 usage, input error or observer unavailable.

## mg_repo_check release-readiness
```
mg_repo_check release-readiness verify|write|check|summary [--root DIR] [--ledger PATH]
mg_repo_check release-readiness --self-test [--keep DIR]
```
- verify: area lines, findings, owner-pending, errors, quality statement, then
  `release readiness integrity: OK|<n> error(s)` and `release readiness: <verdict>; release: HOLD (OD-4)`.
- write: `wrote docs/lab/engineering/release/release-readiness.json and ... (verdict <v>, release HOLD, <n> error(s))`.
- check: `release readiness report: OK (verdict <v>, release HOLD)` or `STALE ...` (exit 1).
- summary: one JSON line. Input errors: stderr `release readiness: error: <message>`, exit 2.
- self-test: `release-readiness self-test: OK (<n> cases)`.

## mg_repo_check offline-probe
```
mg_repo_check offline-probe selftest
mg_repo_check offline-probe watch [--allow-loopback|--deny-loopback] [--expect-exit N] [--timeout S] -- CMD...
mg_repo_check offline-probe smoke [--origin build-tree|package] [--mcp-origin build-tree|package] --cli EXE --mcp EXE
                                  --studio EXE [--qt-bin DIR] [--timeout S] [--out JSON] [--python EXE]
mg_repo_check offline-probe pre-acceptance --studio EXE [--qt-bin DIR] [--timeout S] [--out JSON]
mg_repo_check offline-probe --self-test
mg_repo_check offline-probe child seeded|quiet|exit N      (helper programs for tests)
mg_repo_check offline-probe sink-check N                   (helper: N loopback connections to a proxy sink)
```
Lines: `offline_probe selftest: OK (...)`, `offline smoke: OFFLINE (...)` / `offline smoke: FAILED (...)`,
`pre-acceptance: NO OUTBOUND CONNECTION (...)` / `pre-acceptance: FAILED (<reason>)`,
`offline_probe: observer unavailable: <reason>` (exit 2).

## cmake/release_regression.cmake
```
cmake [-DOUT_DIR=DIR] [-DREQUIRE_COMPLETE_MAPPING=ON] [-DKEEP_PACKAGE=ON] [-DJOBS=N] -P cmake/release_regression.cmake
```
Lines `[run ] <step>`, `[ ok ] <step> exit=0 (<s>s)` / `[FAIL] ...`, final `release regression: clean (manifest ...)`
(exit 0) or `release regression: FAILED at <step> (log ...)` (exit 1).
