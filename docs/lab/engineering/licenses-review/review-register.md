# License release review register (MG-133)

Review date: 2026-11-29. Scope: the Windows x64 package produced by `cmake/MidiGenesisInstall.cmake`
(MG-123 staged tree `build/stage`, 84 files) and the repository source at this commit.
This register records license facts and obligations. **It is not legal advice.**
Release decisions stay with the owner (and counsel where noted).

Status 2026-12-07: `scripts/sbom.py` and its harness were ported to `mg_repo_check sbom` (same options, byte-identical
output; MG-856), still run by CTest `governance.sbom`. The commands below are recorded as they were run on the review
date.

**2026-12-12: the evidence files named here are lost; the claims must be proven again before any release.** This
means the files of MG-299 and MG-579; there is no backup. The files of MG-098 and MG-133 named here were not found in
`.autonomy/evidence` on that day either. The current state of each claim, and what would prove it, is in
[distribution-claims.json](distribution-claims.json).

## Method and evidence

| Step | Evidence |
|---|---|
| SPDX 2.3 SBOM of the repository source (87 files, SHA-1 + SHA-256) and declared dependencies | `python -I scripts/sbom.py` → `.autonomy/evidence/MG-133/source.spdx.json`, `source-sbom.log` (0 unresolved) |
| SPDX 2.3 SBOM of the staged package (every shipped file hashed and mapped to a license) | `python -I scripts/sbom.py --package build/stage` → `.autonomy/evidence/MG-133/stage.spdx.json`, `stage-sbom.log` (**2 unresolved, exit 1 = hold distribution**) |
| Source scan for third-party license text (GPL/LGPL/AGPL, Apache, MPL, foreign copyright lines, non-MIT SPDX tags) in `src/ include/ plugins/ cmake/ scripts/` and top-level CMake files | built into `sbom.py`; only hit is the project `LICENSE` |
| FFmpeg build configuration read from the shipped DLLs' embedded strings | `avutil-59.dll` etc. report `n7.1.3`, "LGPL version 2.1 or later"; configure line has no `--enable-gpl`, `--enable-nonfree` or `--enable-version3`; it has `--enable-zlib` (zlib 1.3.1 path) and `--enable-network` |
| Qt third-party content | Qt 6.11.1 installation `config_qtbase.summary` (bundled zlib, PCRE2, DoubleConversion, libb2, FreeType, HarfBuzz, libjpeg, libpng, md4c, SQLite) and the installed docs `Docs/Qt-6.11.1/qtdoc/licenses-used-in-qt.html` plus per-module `*-attribution-*.html` pages |
| Model / SoundFont / dataset manifests | none: the repository `models/` folder (blocked candidate list, empty SoundFont list, unused Qwen profile) was removed on 2026-12-03 and nothing under `bin/models/` is packaged or mapped by `sbom.py` |
| Automated test | `tests/scripts/test_sbom.py` registered as ctest `governance.sbom` (red run: `.autonomy/evidence/MG-133/red-phase-test.log`) |

## Register

Status values: **cleared-for-distribution** (license permits shipping and every notice/source obligation is
met by the package), **hold** (shipped or would ship, but an obligation or review is open — do not
distribute), **not-shipped** (absent from the package; nothing to distribute).

| # | Component | Shipped as | License | Obligations | Status | Evidence / gap |
|---|---|---|---|---|---|---|
| 1 | MidiGenesis source and binaries (`midigenesis.exe`, `midigenesis_studio.exe`, CLI, core) | `bin/*.exe`, `share/midigenesis/` | MIT | Keep copyright + permission notice (`share/midigenesis/LICENSE`) | cleared-for-distribution | SBOM: 87 source files MIT, source scan clean; vendored SHA-256 and xoshiro256**/SplitMix64 are original implementations (`dependencies.json`) |
| 2 | Sample extension | `bin/extensions/sample_extension/{sample_extension.exe,extension.json}` | MIT (original code, `plugins/sample_extension/`) | as row 1 | cleared-for-distribution | manifest declares `"license": "MIT"`; source scan clean |
| 3 | Qt 6.11.1 libraries actually deployed: Core, Gui, Widgets, Network, Multimedia, Sql, Svg (`Qt6*.dll`); Concurrent is linked but not deployed (no `Qt6Concurrent.dll` in the stage; clean-PATH launch passed in MG-123) | `bin/Qt6*.dll`, `bin/qt.conf` | LGPL-3.0-only (open-source Qt) | Dynamic linking only (met); user can replace DLLs (met); prominent notice (met in `THIRD_PARTY_NOTICES.md`); **accompany with LGPL-3.0 and GPL-3.0 full texts** (not in package); **corresponding-source access** (notice links upstream download only — no written offer, no source mirror); attribution of Qt's bundled third-party code (zlib, PCRE2, DoubleConversion, libb2, md4c, FreeType, HarfBuzz, libpng, libjpeg, Unicode data, tinycbor, etc. per Qt attribution pages) **not in notices** | **hold** | license texts and third-party attribution missing from package; source-offer approach needs owner/counsel decision |
| 4 | Qt plugins deployed by `qt_generate_deploy_app_script` (platforms/qwindows, styles/qmodernwindowsstyle, imageformats gif/ico/jpeg/svg, iconengines/qsvgicon, multimedia ffmpeg + windowsmedia, tls schannel + certonly, networkinformation, generic/qtuiotouch, sqldrivers) and `translations/qt_*.qm` | `plugins/**`, `translations/` | LGPL-3.0-only (libjpeg IJG notice applies to qjpeg) | as row 3 | **hold** | same gaps as row 3. Unneeded deployment: `qsqlibase`, `qsqlmimer`, `qsqloci`, `qsqlodbc`, `qsqlpsql` (only QSQLITE is used by `src/qt/library.cpp`) — recommend excluding to shrink the obligation surface |
| 5 | FFmpeg 7.1.3 via Qt Multimedia | `bin/avcodec-61.dll`, `avformat-61.dll`, `avutil-59.dll`, `swresample-5.dll`, `swscale-8.dll` | LGPL-2.1-or-later (DLL strings; LGPL build, no GPL/nonfree flags). Qt attribution also lists BSD-2/BSD-3/ISC/MIT parts and statically linked zlib (Zlib) | Unmodified shared libraries (met); notice (met); **LGPL-2.1 text** not shipped; **source access** for the exact build (FFmpeg n7.1.3 + Qt's configure line) — notice links upstream only; zlib/BSD attribution not in notices | **hold** | as row 3; build configuration recorded above |
| 6 | SQLite 3.53.0 inside `plugins/sqldrivers/qsqlite.dll` | in the Qt plugin | SQLite Blessing / public-domain dedication (SPDX `blessing`, per Qt attribution page) | None beyond the blessing | cleared-for-distribution (component itself); ships inside row 4, which is on hold | `THIRD_PARTY_NOTICES.md` says "Public domain"; consider aligning wording with Qt's "SQLite Blessing" |
| 7 | Microsoft Visual C++ runtime 14.51 | `bin/vcruntime140*.dll`, `msvcp140*.dll`, `concrt140.dll` (deployed by `InstallRequiredSystemLibraries`) | Microsoft Visual Studio license, distributable-code terms (`LicenseRef-MSVC-Redistributable`) | Redistribute only files on Microsoft's redistribution list, unmodified, as part of the application; no Microsoft trademarks; terms must be accepted by the licensee (owner) | **hold** (pending owner confirmation) | Mapping is in `sbom.py`; the owner must confirm that the Visual Studio 2026 Community license and its distributable-code list cover these exact files for this distribution |
| 8 | Mesa llvmpipe software OpenGL (`opengl32sw.dll`, embedded strings "Mesa 11.2.2", "LLVM 3.6.2") | `bin/opengl32sw.dll` (added by Qt deployment) | Qt docs list "MIT and BSL-1.0" for Mesa llvmpipe; embedded LLVM 3.6 is NCSA-licensed upstream (not verified for this binary) | Attribution required; **no notice, no SBOM mapping** | **hold — UNRESOLVED in SBOM** | Either add a reviewed notice + `sbom.py` rule, or stop deploying it (windeployqt option `--no-opengl-sw`; the studio is a Widgets app and does not request OpenGL) |
| 9 | Direct3D shader compiler (`D3Dcompiler_47.dll`, "Microsoft Corporation. All rights reserved.") | `bin/D3Dcompiler_47.dll` (added by Qt deployment) | Microsoft proprietary; redistribution terms (Windows SDK redist list) **not reviewed** | Unknown until reviewed | **hold — UNRESOLVED in SBOM** | Confirm Windows SDK redistribution terms or stop deploying it (windeployqt option `--no-system-d3d-compiler`; Windows 10/11 ship it in System32) |
| 10 | Optional model candidates: Qwen (local endpoint, user-supplied). Round-1 specialized neural candidates were removed from scope in round 2 (MG-138; archived in `docs/lab/engineering/rounds/archive/round1-neural-candidates.json`) | nothing | unknown — no review performed | Full rights review before any use | not-shipped | the repository candidate manifest was removed on 2026-12-03; `sbom.py` flags anything under `bin/models/` and any weight file (`*.onnx`, `*.safetensors`, `*.gguf`, `*.pt`, ...) in a package |
| 11 | SoundFonts / FluidSynth | nothing (user-installed, see rows 14-15) | FluidSynth LGPL-2.1-or-later (primary source: the project's own `LICENSE` at tag v2.6.3, SHA-256 `20e50fe7aae3e56378ebf0417d9de904f55a0e61e4df315333e632a4d3555d95`, row 14); FluidR3_GM MIT (primary source: the author's own `README` statement, SHA-256 `2f92d462684629f207e43815115b79d7f1ce130d30ca8792b7d82b398a8306f9`, row 15); both recorded as `licence_sources` of claims DC-07 and DC-08 in `distribution-claims.json` and checked by governance.distribution (MG-1738) | None for distribution while not shipped | not-shipped | `soundfonts.json` is empty; `*.sf2/*.sf3/*.sfz/*.dls` in a package are unresolved by `sbom.py`; no FluidSynth DLL in the package (MG-294 loads a user-installed library at run time) |
| 14 | FluidSynth 2.6.3 (optional sampled backend, MG-294) | nothing: user-installed, loaded at run time from the user-configured path; never linked, bundled or downloaded by MidiGenesis | LGPL-2.1-or-later (header notice; `LICENSE` at tag v2.6.3 = LGPL-2.1 text, SHA-256 `20e50fe7aae3e56378ebf0417d9de904f55a0e61e4df315333e632a4d3555d95`). The official zip also carries `SDL3.dll` 3.2.10 (zlib license) and `sndfile.dll` 1.2.2 (libsndfile, LGPL-2.1-or-later), which stay inside the user's install | None while not shipped. If a future package ever bundled it: LGPL-2.1 text, notice, replaceable DLL, corresponding source | not-shipped (optional, user-installed) | Source: official GitHub release `FluidSynth/fluidsynth` v2.6.3 (2026-11-22), asset `fluidsynth-v2.6.3-win10-x64-cpp11.zip`, 2732393 bytes, SHA-256 `5522023a247de0e7d27c7678733d5abe7a591ef3b5fa400a520b8b50e0ae3791` (equals GitHub's published digest); `libfluidsynth-3.dll` version resource "Licensed under the terms of the LGPL v2.1". Evidence: `.autonomy/evidence/MG-098/real-fluidsynth/` |
| 15 | FluidR3_GM SoundFont (General MIDI, Frank Wen) | nothing: user-installed; approved by SHA-256 in the user-local manifest | MIT. Primary source: the author's own statement in the upstream `README` (Frank Wen, "release Fluid under the MIT license"), carried unchanged in the Debian package at `usr/share/doc/fluid-soundfont-gm/README`, SHA-256 `2f92d462684629f207e43815115b79d7f1ce130d30ca8792b7d82b398a8306f9`. The `COPYING` file that README names is not in the reviewed package. Secondary context only, not the licence source: the Debian `copyright` file (a packager's summary), SHA-256 `f2f5e6358fc7c1fe62aafc6c8229c4c5898e5afb0d4ce1322b15362a8cbd600e`. Debian packaging itself is GPL-2+ and is not used | None while not shipped (MIT notice if ever bundled) | not-shipped (optional, user-installed) | Source: Debian 13 package `fluid-soundfont-gm_3.1-5.3_all.deb` from deb.debian.org, 119610208 bytes, SHA-256 `6f531493ac4e4d9772fd96b2488ea1790af81c196135fbdd25997da0781fc60e` (equals packages.debian.org); `FluidR3_GM.sf2` 148398306 bytes, SHA-256 `74594e8f4250680adf590507a306655a299935343583256f3b722c48a1bc1cb0`. Rejected alternative: GeneralUser GS 2.0.3 (license grants use but states some sample origins are uncertain) |
| 12 | Datasets / MIDI corpora | nothing | n/a | Review before use | not-shipped | Only original project fixtures exist (`tests/fixtures`); no dataset in the package or manifests |
| 13 | Build and development tools (Visual Studio/MSVC, Windows SDK, CMake, Git, Spec Kit, Python) | nothing | various (recorded in SBOM as `BUILD_TOOL_OF` / `DEV_TOOL_OF`) | none for distribution | not-shipped | `dependencies.json` |

**Result: distribution is on hold.** The SBOM run against the staged package exits 1 (two unmapped files),
and rows 3–5 and 7 have open notice/source-offer/terms obligations even though their files are mapped.

## Follow-up applied after the first audit (2026-11-30)

- `opengl32sw.dll` and `D3Dcompiler_47.dll` are no longer deployed (`--no-opengl-sw`,
  `--no-system-d3d-compiler` in `cmake/MidiGenesisInstall.cmake`); rows 8 and 9 are now not-shipped.
- Only the `qsqlite` SQL driver is deployed (the other five are excluded).
- Round 3 note (MG-579, 2026-12-01): the studio now links Qt OpenGL and OpenGLWidgets when available (MG-429), so
  row 8's remark that the studio "does not request OpenGL" no longer holds; `opengl32sw.dll` is still not deployed (the
  accelerated surface uses the system OpenGL driver and falls back to software raster). Module list:
  `docs/lab/engineering/release/packaging.md`.
- The package now ships, from the developer's own Qt installation, `share/midigenesis/licenses/`:
  `Qt-LICENSE-LGPL3-GPL3.txt` (LGPL-3.0 + GPL-3.0 texts), `FFmpeg-LGPL-2.1-or-later.txt`,
  `Qt-third-party-attributions.html` (Qt's "licenses used in Qt" page, covering zlib, PCRE2, FreeType,
  HarfBuzz, libpng, libjpeg, md4c, FFmpeg parts, SQLite, …) and `GNU-FDL-1.3.txt` (the documentation
  license of that page). `cmake/check_package.cmake` fails if any is missing or an excluded component returns.
- Re-run of `python -I scripts/sbom.py --package build/stage`: 81 package files, **0 unresolved**.

Rows 3–5 remain **hold** only for the corresponding-source mechanism (action 3) and row 7 for the
owner's confirmation of the VC++ redistribution terms (action 5).

## Follow-up applied after the owner decisions of 2026-12-01

- **Package contents** (owner: "Add both tools, keep DLLs"): the package now also ships `bin/midigenesis_ws.exe`
  (workspace command line: Qt Core, Qt Sql and the `qsqlite` driver, deployed by its own windeployqt step with the
  same exclusions) and `bin/midigenesis_mcp.exe` (MCP stdio server, Qt-free). Both are MIT, original code (row 1;
  `sbom.py` maps them). The app-local VC++ runtime DLLs stay (row 7, OD-2). `check_package.py` requires both and
  `--launch` starts each with `--version` on a clean PATH. The deployed Qt libraries (row 3) now also include
  `Qt6OpenGL.dll` and `Qt6OpenGLWidgets.dll` (optional accelerated roll surface, MG-429); the 2026-12-01 package
  ships 9 Qt DLLs, 5 FFmpeg DLLs and 14 Qt plugins (85 files).
- **Qt third-party attributions** (owner, OD-3: "Generate full page"): `Qt-third-party-attributions.html` is no
  longer a copy of Qt's overview page. The last install step generates it with `mg_repo_check qt-attribution generate` from the
  deployed tree and the Qt documentation installed with Qt: every shipped Qt DLL and plugin, mapped to its Qt
  module (including Qt OpenGL / OpenGLWidgets, linked by MG-429), and every third-party component the Qt
  documentation lists for those modules, with its copyright notices and full license texts. An unmapped Qt DLL or
  plugin stops the install; `check_package.py` and CTest `governance.qt_attribution` refuse a shipped Qt DLL or
  plugin that the page does not cover. The attribution gap noted in rows 3 to 5 is closed. Evidence:
  `.autonomy/evidence/MG-579/packaging-follow-up/`. Distribution stays on hold (OD-4).

## MG-294 review (2026-11-30): optional FluidSynth and SoundFont

Owner approval (2026-11-30): install FluidSynth (LGPL) and a free General MIDI SoundFont, after license
checks. Each download was verified (official source, version, size, SHA-256, license text) before use and
stored outside the repository (`%LOCALAPPDATA%\MidiGenesis\third_party\<name>\<version>`); nothing was
committed or added to the package (rows 14 and 15). MidiGenesis dynamically loads the user's FluidSynth DLL
at run time (no link-time dependency) and uses a SoundFont only when its SHA-256 has an approved manifest
entry; otherwise the original oscillator is used. Shipping either component would need a new review.

## Owner actions (required before any distribution)

1. ~~Exclude `opengl32sw.dll` and `D3Dcompiler_47.dll`~~ — done.
2. ~~Ship the LGPL-3.0, GPL-3.0 and LGPL-2.1 texts~~ — done (`share/midigenesis/licenses/`).
3. Choose the LGPL corresponding-source mechanism for Qt 6.11.1 and FFmpeg n7.1.3 (written offer, or a
   maintained source mirror for the exact versions and Qt's FFmpeg configure line) — counsel review advised.
4. ~~Ship Qt's third-party attributions~~ — done via `Qt-third-party-attributions.html`; review that it
   matches the deployed modules before release.
5. Confirm the Visual C++ runtime redistribution terms for the exact files deployed (row 7).
6. ~~Drop the unused SQL driver plugins~~ — done.
7. Re-run `mg_repo_check sbom --package <install-prefix> --out sbom.spdx.json` on the final release
   tree; it must exit 0, and this register must be updated, before publication.

## MG-299 packaging and licensing review (2026-11-30)

This register is preserved as the MG-133 history. The current distribution state is the claim register
[distribution-claims.json](distribution-claims.json), checked by `mg_repo_check distribution`
(CTest `governance.distribution`), with facts and the open owner decisions in
[packaging-review.md](packaging-review.md): owner action 3 above is OD-1 (corresponding-source mechanism),
action 5 is OD-2 (VC++ runtime terms), action 4 is OD-3 (attribution completeness); publication is OD-4 and the
local-model license wording OD-5. The clean Windows install is pending human validation (procedure in the review).
Distribution remains on hold until those decisions are taken.

Owner decisions 2026-11-30 (see packaging-review.md, "Decided owner decisions"): OD-1 written offer (in the
notices; counsel review still advised), OD-2 verify then ship (verified against the Visual Studio 2026
distributable-code list), OD-4 hold (no tag, release or publication), OD-5 name the tested local model. OD-3 stays
open (Qt component notices and license texts not shipped). Distribution remains on hold.
