# License release review register (MG-133)

Review date: 2026-11-29. Scope: the Windows x64 package produced by `cmake/MidiGenesisInstall.cmake`
(MG-123 staged tree `build/stage`, 84 files) and the repository source at this commit.
This register records license facts and obligations. **It is not legal advice.**
Release decisions stay with the owner (and counsel where noted).

## Method and evidence

| Step | Evidence |
|---|---|
| SPDX 2.3 SBOM of the repository source (87 files, SHA-1 + SHA-256) and declared dependencies | `python -I scripts/sbom.py` → `.autonomy/evidence/MG-133/source.spdx.json`, `source-sbom.log` (0 unresolved) |
| SPDX 2.3 SBOM of the staged package (every shipped file hashed and mapped to a license) | `python -I scripts/sbom.py --package build/stage` → `.autonomy/evidence/MG-133/stage.spdx.json`, `stage-sbom.log` (**2 unresolved, exit 1 = hold distribution**) |
| Source scan for third-party license text (GPL/LGPL/AGPL, Apache, MPL, foreign copyright lines, non-MIT SPDX tags) in `src/ include/ plugins/ cmake/ scripts/` and top-level CMake files | built into `sbom.py`; only hit is the project `LICENSE` |
| FFmpeg build configuration read from the shipped DLLs' embedded strings | `avutil-59.dll` etc. report `n7.1.3`, "LGPL version 2.1 or later"; configure line has no `--enable-gpl`, `--enable-nonfree` or `--enable-version3`; it has `--enable-zlib` (zlib 1.3.1 path) and `--enable-network` |
| Qt third-party content | Qt 6.11.1 installation `config_qtbase.summary` (bundled zlib, PCRE2, DoubleConversion, libb2, FreeType, HarfBuzz, libjpeg, libpng, md4c, SQLite) and the installed docs `Docs/Qt-6.11.1/qtdoc/licenses-used-in-qt.html` plus per-module `*-attribution-*.html` pages |
| Model / SoundFont / dataset manifests | `models/manifests/candidates.json` (6 entries, all `blocked`, `bundled: false`, no files), `models/manifests/soundfonts.json` (empty) |
| Automated test | `tests/scripts/test_sbom.py` registered as ctest `governance.sbom` (red run: `.autonomy/evidence/MG-133/red-phase-test.log`) |

## Register

Status values: **cleared-for-distribution** (license permits shipping and every notice/source obligation is
met by the package), **hold** (shipped or would ship, but an obligation or review is open — do not
distribute), **not-shipped** (absent from the package; nothing to distribute).

| # | Component | Shipped as | License | Obligations | Status | Evidence / gap |
|---|---|---|---|---|---|---|
| 1 | MidiGenesis source and binaries (`midigenesis.exe`, `midigenesis_studio.exe`, CLI, core, manifests, `qwen.json` profile) | `bin/*.exe`, `bin/models/**/*.json`, `share/midigenesis/` | MIT | Keep copyright + permission notice (`share/midigenesis/LICENSE`) | cleared-for-distribution | SBOM: 87 source files MIT, source scan clean; vendored SHA-256 and xoshiro256**/SplitMix64 are original implementations (`dependencies.json`) |
| 2 | Sample extension | `bin/extensions/sample_extension/{sample_extension.exe,extension.json}` | MIT (original code, `plugins/sample_extension/`) | as row 1 | cleared-for-distribution | manifest declares `"license": "MIT"`; source scan clean |
| 3 | Qt 6.11.1 libraries actually deployed: Core, Gui, Widgets, Network, Multimedia, Sql, Svg (`Qt6*.dll`); Concurrent is linked but not deployed (no `Qt6Concurrent.dll` in the stage; clean-PATH launch passed in MG-123) | `bin/Qt6*.dll`, `bin/qt.conf` | LGPL-3.0-only (open-source Qt) | Dynamic linking only (met); user can replace DLLs (met); prominent notice (met in `THIRD_PARTY_NOTICES.md`); **accompany with LGPL-3.0 and GPL-3.0 full texts** (not in package); **corresponding-source access** (notice links upstream download only — no written offer, no source mirror); attribution of Qt's bundled third-party code (zlib, PCRE2, DoubleConversion, libb2, md4c, FreeType, HarfBuzz, libpng, libjpeg, Unicode data, tinycbor, etc. per Qt attribution pages) **not in notices** | **hold** | license texts and third-party attribution missing from package; source-offer approach needs owner/counsel decision |
| 4 | Qt plugins deployed by `qt_generate_deploy_app_script` (platforms/qwindows, styles/qmodernwindowsstyle, imageformats gif/ico/jpeg/svg, iconengines/qsvgicon, multimedia ffmpeg + windowsmedia, tls schannel + certonly, networkinformation, generic/qtuiotouch, sqldrivers) and `translations/qt_*.qm` | `plugins/**`, `translations/` | LGPL-3.0-only (libjpeg IJG notice applies to qjpeg) | as row 3 | **hold** | same gaps as row 3. Unneeded deployment: `qsqlibase`, `qsqlmimer`, `qsqloci`, `qsqlodbc`, `qsqlpsql` (only QSQLITE is used by `src/qt/library.cpp`) — recommend excluding to shrink the obligation surface |
| 5 | FFmpeg 7.1.3 via Qt Multimedia | `bin/avcodec-61.dll`, `avformat-61.dll`, `avutil-59.dll`, `swresample-5.dll`, `swscale-8.dll` | LGPL-2.1-or-later (DLL strings; LGPL build, no GPL/nonfree flags). Qt attribution also lists BSD-2/BSD-3/ISC/MIT parts and statically linked zlib (Zlib) | Unmodified shared libraries (met); notice (met); **LGPL-2.1 text** not shipped; **source access** for the exact build (FFmpeg n7.1.3 + Qt's configure line) — notice links upstream only; zlib/BSD attribution not in notices | **hold** | as row 3; build configuration recorded above |
| 6 | SQLite 3.53.0 inside `plugins/sqldrivers/qsqlite.dll` | in the Qt plugin | SQLite Blessing / public-domain dedication (SPDX `blessing`, per Qt attribution page) | None beyond the blessing | cleared-for-distribution (component itself); ships inside row 4, which is on hold | `THIRD_PARTY_NOTICES.md` says "Public domain"; consider aligning wording with Qt's "SQLite Blessing" |
| 7 | Microsoft Visual C++ runtime 14.51 | `bin/vcruntime140*.dll`, `msvcp140*.dll`, `concrt140.dll` (deployed by `InstallRequiredSystemLibraries`) | Microsoft Visual Studio license, distributable-code terms (`LicenseRef-MSVC-Redistributable`) | Redistribute only files on Microsoft's redistribution list, unmodified, as part of the application; no Microsoft trademarks; terms must be accepted by the licensee (owner) | **hold** (pending owner confirmation) | Mapping is in `sbom.py`; the owner must confirm that the Visual Studio 2026 Community license and its distributable-code list cover these exact files for this distribution |
| 8 | Mesa llvmpipe software OpenGL (`opengl32sw.dll`, embedded strings "Mesa 11.2.2", "LLVM 3.6.2") | `bin/opengl32sw.dll` (added by Qt deployment) | Qt docs list "MIT and BSL-1.0" for Mesa llvmpipe; embedded LLVM 3.6 is NCSA-licensed upstream (not verified for this binary) | Attribution required; **no notice, no SBOM mapping** | **hold — UNRESOLVED in SBOM** | Either add a reviewed notice + `sbom.py` rule, or stop deploying it (windeployqt option `--no-opengl-sw`; the studio is a Widgets app and does not request OpenGL) |
| 9 | Direct3D shader compiler (`D3Dcompiler_47.dll`, "Microsoft Corporation. All rights reserved.") | `bin/D3Dcompiler_47.dll` (added by Qt deployment) | Microsoft proprietary; redistribution terms (Windows SDK redist list) **not reviewed** | Unknown until reviewed | **hold — UNRESOLVED in SBOM** | Confirm Windows SDK redistribution terms or stop deploying it (windeployqt option `--no-system-d3d-compiler`; Windows 10/11 ship it in System32) |
| 10 | Optional model candidates: Qwen (local endpoint, user-supplied). Round-1 specialized neural candidates were removed from scope in round 2 (MG-138; archived in `docs/archive/round1-neural-candidates.json`) | nothing (manifests only) | unknown — no review performed | Full rights review before any use | not-shipped (`blocked`, `bundled: false`, `files: []`) | `candidates.json`; `sbom.py` flags any bundled/file-bearing unapproved entry and any weight file (`*.onnx`, `*.safetensors`, `*.gguf`, `*.pt`, ...) in a package |
| 11 | SoundFonts / FluidSynth | nothing | n/a (FluidSynth would be LGPL-2.1-or-later) | Review before integration | not-shipped | `soundfonts.json` is empty; `*.sf2/*.sf3/*.sfz/*.dls` in a package are unresolved by `sbom.py` |
| 12 | Datasets / MIDI corpora | nothing | n/a | Review before use | not-shipped | Only original project fixtures exist (`tests/fixtures`); no dataset in the package or manifests |
| 13 | Build and development tools (Visual Studio/MSVC, Windows SDK, CMake, Git, Spec Kit, Python) | nothing | various (recorded in SBOM as `BUILD_TOOL_OF` / `DEV_TOOL_OF`) | none for distribution | not-shipped | `dependencies.json` |

**Result: distribution is on hold.** The SBOM run against the staged package exits 1 (two unmapped files),
and rows 3–5 and 7 have open notice/source-offer/terms obligations even though their files are mapped.

## Follow-up applied after the first audit (2026-11-30)

- `opengl32sw.dll` and `D3Dcompiler_47.dll` are no longer deployed (`--no-opengl-sw`,
  `--no-system-d3d-compiler` in `cmake/MidiGenesisInstall.cmake`); rows 8 and 9 are now not-shipped.
- Only the `qsqlite` SQL driver is deployed (the other five are excluded).
- The package now ships, from the developer's own Qt installation, `share/midigenesis/licenses/`:
  `Qt-LICENSE-LGPL3-GPL3.txt` (LGPL-3.0 + GPL-3.0 texts), `FFmpeg-LGPL-2.1-or-later.txt`,
  `Qt-third-party-attributions.html` (Qt's "licenses used in Qt" page, covering zlib, PCRE2, FreeType,
  HarfBuzz, libpng, libjpeg, md4c, FFmpeg parts, SQLite, …) and `GNU-FDL-1.3.txt` (the documentation
  license of that page). `scripts/check_package.py` fails if any is missing or an excluded component returns.
- Re-run of `python -I scripts/sbom.py --package build/stage`: 81 package files, **0 unresolved**.

Rows 3–5 remain **hold** only for the corresponding-source mechanism (action 3) and row 7 for the
owner's confirmation of the VC++ redistribution terms (action 5).

## Owner actions (required before any distribution)

1. ~~Exclude `opengl32sw.dll` and `D3Dcompiler_47.dll`~~ — done.
2. ~~Ship the LGPL-3.0, GPL-3.0 and LGPL-2.1 texts~~ — done (`share/midigenesis/licenses/`).
3. Choose the LGPL corresponding-source mechanism for Qt 6.11.1 and FFmpeg n7.1.3 (written offer, or a
   maintained source mirror for the exact versions and Qt's FFmpeg configure line) — counsel review advised.
4. ~~Ship Qt's third-party attributions~~ — done via `Qt-third-party-attributions.html`; review that it
   matches the deployed modules before release.
5. Confirm the Visual C++ runtime redistribution terms for the exact files deployed (row 7).
6. ~~Drop the unused SQL driver plugins~~ — done.
7. Re-run `python -I scripts/sbom.py --package <install-prefix> --out sbom.spdx.json` on the final release
   tree; it must exit 0, and this register must be updated, before publication.
