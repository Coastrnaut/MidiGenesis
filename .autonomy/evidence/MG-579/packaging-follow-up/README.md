# MG-579 follow-up: package tools and complete Qt attributions (2026-12-01)

Owner decisions (chat, 2026-12-01; record `owner-decisions-2026-12-01.md`):

- OD-3: "Generate full page".
- Package: "Add both tools, keep DLLs".

This is a follow-up to an already-specified feature (MG-579, release and packaging docs), not a new feature: no
spec directory, ID or status changed. The note is repeated in `docs/round3/migration.md`. The release stays on hold
(OD-4): no tag, no release, no publication.

## Changes

- `cmake/MidiGenesisInstall.cmake`: installs `midigenesis_mcp` (Qt-free) and `midigenesis_ws` (with its own
  `qt_generate_deploy_app_script` step and the studio's exclusions); keeps `InstallRequiredSystemLibraries`
  (app-local VC++ runtime, OD-2); no longer copies Qt's `licenses-used-in-qt.html`; the last install step runs
  `scripts/qt_attribution.py generate` on the installed tree (an unmapped Qt DLL or plugin stops the install).
- `scripts/qt_attribution.py` (new): generate and check the attribution page; sources are only the Qt 6.11.1
  documentation installed with Qt (`Docs/Qt-6.11.1/<module>/<module>-attribution-*.html`); nothing downloaded.
  The `qt_attribution.json` files in the Qt kit belong to CMake helper modules and Wayland protocol files, none of
  which is deployed on Windows.
- `scripts/check_package.py`: requires `bin/midigenesis_ws.exe` and `bin/midigenesis_mcp.exe`, launches both with
  `--version` on a clean PATH, `--no-gui` skips the windowed studio smoke test, refuses uncovered Qt files.
- `scripts/sbom.py`: maps the two executables to MIT.
- Docs: `docs/licenses/{packaging-review.md, distribution-claims.json (DC-15 verified, DC-18 revisit text),
  review-register.md, THIRD_PARTY_NOTICES.md}`, `docs/guides/build.md`, `docs/round3/migration.md`.
- Tests: `tests/scripts/test_qt_attribution.py` (CTest `governance.qt_attribution`, 11 cases, red first:
  `red-phase.log`); `tests/scripts/test_distribution_check.py` adapted (no open decision remains in the live
  register; refusal cases reopen OD-3 in a temporary fixture).

## Evidence (this worktree, Release, offline)

| File | Result |
|---|---|
| `red-phase.log` | 11/11 failing before the script existed |
| `cpack.log` | ZIP `MidiGenesis-0.1.0-win64.zip` generated; attribution page written by the install step (28 shipped Qt files, 8 modules, 61 components) |
| `package-check.log`, `package-manifest.json` | `check_package.py --zip ... --launch --no-gui`: 85 files, problems 0; clean-PATH launches of `midigenesis.exe --version`, `catalog`, `midigenesis_ws.exe --version`, `midigenesis_mcp.exe --version` all exit 0 |
| `tools-clean-path.log` | clean PATH (package `bin` + System32): `midigenesis_ws` create/info/validate a workspace (Qt Sql + SQLite plugin) exit 0; `midigenesis_mcp` initialize + tools/list over stdio, 70 tools |
| `od3-qt-attribution.log` | `qt_attribution.py check --qt-docs`: 28 shipped Qt files covered, every page matches the Qt documentation; the shipped file list, modules and components with license statements (no license text in the log) |
| `sbom.log`, `package.spdx.json` | 0 unresolved |
| `distribution-check.log` | 19 claims, open-owner-decision 0, problems 0 (OD-4 hold and DC-17 pending listed) |
| `ctest-governance-docs.log` | `ctest -R "^(governance|docs)\."` on the Release build |

Not done here: the studio smoke test was skipped (`--no-gui`, it shows a window; the host is used over Remote
Desktop); the clean Windows Sandbox install (DC-17) stays pending human validation.
