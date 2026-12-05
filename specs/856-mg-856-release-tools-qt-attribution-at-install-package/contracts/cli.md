# CLI contract: MG-856 (R6-281)

All subcommands accept the global `--root DIR` and `--self-test` of mg_repo_check. Exit 0 no problems, 1 problems
(or failed self-test case), 2 usage or unreadable input.

- `mg_repo_check qt-attribution generate --qt-docs DIR --package DIR [--out FILE] [--qt-version V]`
  prints `wrote <name>: N shipped Qt files, M modules, K components`; refusal `ERROR: <reason>` exit 2.
- `mg_repo_check qt-attribution check --package DIR [--attribution FILE] [--qt-docs DIR]`
  prints `FAIL: <problem>` lines, else `OK: N shipped Qt files covered[, pages match the Qt documentation]`.
- `mg_repo_check check-package <prefix> [--manifest OUT] [--source TEXT] [--launch] [--no-gui]
  [--launch-results FILE] [--launch-plan]` prints `FAIL: <problem>` lines and
  `<n> files, <bytes> bytes; launches: <repr>; problems: <k>`.
- `cmake [-DMG_PKG_TOOL=EXE] (-DMG_PKG_PREFIX=DIR | -DMG_PKG_ZIP=FILE) [-DMG_PKG_MANIFEST=OUT] [-DMG_PKG_LAUNCH=ON]
  [-DMG_PKG_NO_GUI=ON] -P cmake/check_package.cmake`: exit code of the check (0/1).
- `mg_repo_check sbom [--package DIR] [--out FILE] [--created TS]`: `SBOM <out>: ...`; unresolved items exit 1 with
  `UNRESOLVED ...` and `HOLD DISTRIBUTION ...`.
- `mg_repo_check distribution [--manifest FILE | --package DIR] [--sbom FILE] [--report FILE]`: `FAIL:` lines, the
  claims summary and the open decisions / holds / pending sections.
- `cmake -DMG_QT_ATTRIBUTION_TOOL=EXE -DMG_QT_DOCS=DIR -DMG_QT_PACKAGE=DIR [-DMG_QT_ROOT=DIR] -P cmake/qt_attribution.cmake`.
- `--plant DIR` (all four): writes each planted case folder with `cmd.txt` for the parity run.

Launch results file (driver output, check-package input): per launch two lines, `L<TAB><exit><TAB><program>[<TAB><arg>...]`
and `E<TAB><first 300 characters of stderr with CR, LF and TAB replaced by spaces>`.
