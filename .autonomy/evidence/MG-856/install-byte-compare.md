# MG-856: real install, former install rule (Python) versus new install rule (no Python)

Host: the slot's Release build of the base commit plus this feature, Qt 6.11.1 (msvc2022_64) with its documentation
(`<Qt>/Docs/Qt-6.11.1`). Paths below are relative to the slot root; logs stay in the gitignored out/ folder.

1. `out/mg856/install-old`: `cmake --install build/windows-msvc --config Release --prefix <abs>/out/mg856/install-old`
   with the former rule (install(CODE) calling `python -I scripts/qt_attribution.py generate`), Python on PATH.
2. `out/mg856/install-new`: the same command with the new rule (install(CODE) including cmake/qt_attribution.cmake,
   which runs `mg_repo_check qt-attribution generate`) and every Python directory removed from PATH (`which python py`
   found nothing). Exit 0; the install printed `wrote Qt-third-party-attributions.html: 28 shipped Qt files,
   8 modules, 61 components`, the same line as step 1.

## Results

| Output | Comparison | Result |
|---|---|---|
| share/midigenesis/licenses/Qt-third-party-attributions.html | install-old (Python) vs install-new (C++), `cmp` | identical, SHA-256 8186f0b9e5f9943188761b5b9dfc2ecca464e1e58d1198603165efe590c8569d |
| File list of the two trees | `diff -rq` | same 84 files; only bin/midigenesis.exe, midigenesis_mcp.exe, midigenesis_studio.exe, midigenesis_ws.exe and midigenesis_ws_mcp.exe differ in bytes (the Release build relinked them between the two installs after the CMake re-configure; not a tool difference) |
| Package report (manifest) | `python -I scripts/check_package.py install-old` vs `mg_repo_check check-package install-new --source out/mg856/install-old` | every field equal (schema, counts, total bytes 108816776, problems []); file entries equal except the SHA-256 of the five relinked executables |
| SBOM package part | `scripts/sbom.py --package install-old` vs `mg_repo_check sbom --package install-new` (`--created 2026-01-01T00:00:00Z`) | same 84 `./package/` files and concluded licenses; checksums equal except the five relinked executables |

On one and the same tree (install-old) the new tools are byte-identical to the former ones: see parity.md, section
"Current tree" (attribution page check and regeneration, package report, repository SBOM, package SBOM, distribution
report: all exits, defect lines, outputs and written files equal). CTest governance.r6_install_without_python repeats
the install-time page, the package check and the SBOM without Python on a fixed synthetic tree against golden files
made by the former tools (tests/repo_check/r6-281/golden/).

Release stays on hold (OD-4): nothing was tagged, uploaded or published; the install and checks ran offline.
