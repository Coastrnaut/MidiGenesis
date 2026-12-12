# Packaging and licensing review (MG-299)

Review date: 2026-11-30. Scope: the Windows x64 ZIP package produced by `cmake/MidiGenesisInstall.cmake`
(MG-123), its SBOM (`mg_repo_check sbom`, MG-133), the optional user-installed components (MG-294, MG-296) and the
external services the studio can use. This document records facts, obligations and open owner decisions. **It is
not legal advice.** It extends, and does not replace, the MG-133 register in [review-register.md](review-register.md).

Every distribution statement is a claim in [distribution-claims.json](distribution-claims.json) with exactly one
status: `verified` (evidence cited), `not-shipped` (forbidden file patterns, or an external service with nothing to
ship), `open-owner-decision` (listed below), `on-hold` (an owner decision to hold, with a revisit condition) or
`pending-human-validation`. `mg_repo_check distribution`
refuses any other status, missing evidence, an uncovered dependency, a bundled optional asset, a missing or empty
license text, a stale notices file, an SBOM gap and a missing LGPL statement (CTest `governance.distribution`).

**2026-12-12: the evidence files named here are lost; the claims must be proven again before any release.** They
are the seven files under `.autonomy/evidence/MG-299/` and the three under `.autonomy/evidence/MG-579/`; there is no
backup. Where this page says "verified" or "record", read it as the state on the review date. Claims DC-01 to DC-06,
DC-12, DC-15, DC-16 and DC-19 now have the status `evidence-lost`, and DC-18 stays `on-hold` with its record lost. The
claim register says what would prove each one, and `mg_repo_check distribution` refuses a package until that is done. The
owner's decisions themselves have not changed.

## 1. Qt (and FFmpeg) LGPL: relinking and corresponding source

Facts:

- Qt 6.11.1 (open-source installation; `C:\Qt\licenseInfo.txt` reports "License type [Opensource]") is used
  under LGPL-3.0-only. The Qt license file in the installation (S171) states that most of Qt is available under
  LGPLv3 and that some tools and add-ons are GPLv3 only; the studio uses only LGPL modules (Core, Gui, Widgets,
  Network, Multimedia, Sql, Concurrent; Svg plugins as deployed; since MG-429 also the optional OpenGL and
  OpenGLWidgets modules). The workspace CLI `midigenesis_ws` uses Core and Sql only; the MCP server
  `midigenesis_mcp` uses no Qt (both shipped since the owner decision of 2026-12-01).
- Qt and the FFmpeg n7.1.3 libraries bundled by Qt Multimedia are shipped as separate, unmodified DLLs next to
  the executables; nothing is statically linked. A user can replace them with compatible builds (the LGPL-3.0
  section 4(d)(1) "suitable shared library mechanism"); the package already ships the LGPL-3.0/GPL-3.0 and
  LGPL-2.1 texts (MG-133 follow-up) and, since OD-3 (2026-12-01), a generated Qt third-party attribution page
  with every component's copyright notices and license texts.
- LGPL-3.0 section 4(e) requires "Installation Information" only where GPL-3.0 section 6 would, i.e. when object
  code is conveyed in or with a User Product as part of transferring that product (S171). A downloadable ZIP is
  not conveyed with a device, and in any case running with a replaced DLL needs no keys, signatures or installer
  data (stated in the notices).
- Corresponding source: the notices name the exact versions and the upstream source locations
  (download.qt.io, code.qt.io for Qt's FFmpeg build scripts, ffmpeg.org). Owner decision OD-1 (2026-11-30): a
  **written offer**, now in the notices (section "Written offer for corresponding source (Qt and FFmpeg)"): valid
  for at least three years from the last distribution of the binary, to any third party, for the complete
  corresponding source of the exact Qt and FFmpeg versions shipped, at no more than the cost of physically
  performing distribution, requested by an issue in https://github.com/Coastrnaut/MidiGenesis. No e-mail or postal
  address is given. Counsel review is still advised before public release.

Round 3 amendment (MG-579, 2026-12-01): MG-429 links the LGPL Qt modules OpenGL and OpenGLWidgets into the studio
when the Qt kit provides them (optional accelerated piano-roll surface; the software raster path stays complete). A
package built with them is expected to contain `Qt6OpenGL.dll` and `Qt6OpenGLWidgets.dll` (unmodified, dynamically
linked, same LGPL-3.0 terms and written offer as the other Qt modules). This is not yet verified on a staged package;
`check_package.py`, `sbom.py`, `distribution_check.py` and the OD-3 attribution coverage must be re-run before any
release. `opengl32sw.dll` stays excluded. The module list is maintained in `docs/lab/engineering/release/packaging.md`.

Change in MG-299: `THIRD_PARTY_NOTICES.md` now has the section "Qt and FFmpeg (LGPL): relinking and corresponding
source" with each statement the checker requires (dynamic linking, unmodified, replace/relink, versions, source
locations, the shipped license texts, and the source mechanism). The checker refuses notices that claim a written
offer while OD-1 is open; since OD-1 was decided it requires the written-offer section with each element (duration,
last distribution, any third party, complete corresponding source, exact versions, cost limit, GitHub issue channel)
and refuses any e-mail address in the notices.

## 2. Microsoft Visual C++ runtime

Facts: `InstallRequiredSystemLibraries` deploys `vcruntime140.dll`, `vcruntime140_1.dll`, `msvcp140*.dll` and
`concrt140.dll` (14.51) from `VC\Redist\MSVC\14.51.36231\x64\Microsoft.VC145.CRT`. The Visual Studio 18 Community
installation's `Licenses\1033\Redist.txt` (S170) contains only a pointer to the online distributable-code list
(`https://aka.ms/vs/18/redistribution`); that list could not be read in the first, offline pass.

Owner decision OD-2 (2026-11-30): verify, then ship. Microsoft's official "Distributable Code Files for Visual Studio
2026 and later" page (S200, read once on 2026-11-30) allows licensed Community users to distribute with a program
any file within `[VisualStudioFolder]\VC\redist` and its subfolders, unmodified, except the `debug_nonredist`
folders. All 8 shipped CRT DLLs (`concrt140.dll`, `msvcp140.dll`, `msvcp140_1.dll`, `msvcp140_2.dll`,
`msvcp140_atomic_wait.dll`, `msvcp140_codecvt_ids.dll`, `vcruntime140.dll`, `vcruntime140_1.dll`) are byte-identical
to `VC\Redist\MSVC\14.51.36231\x64\Microsoft.VC145.CRT`
(`.autonomy/evidence/MG-299/owner-decisions/od2-crt-provenance.log`). DC-06 is verified; the page is a living
document, so re-verify it at each release.

## 3. Optional assets (never bundled)

FluidSynth 2.6.3 (+ SDL3 and libsndfile from its official zip), SoundFonts (FluidR3_GM approved for user
installation only), libprojectM 4.1.8 and its presets, GLEW 2.3.1 and model weights are user-installed and loaded
from user-configured paths at run time (MG-294, MG-296). Each is a `not-shipped` claim with forbidden file
patterns; the checker refuses any matching file anywhere in a package (case-insensitive). Shipping any of them
would need a new review and new notices.

## 4. API and local-model terms

- Anthropic Claude API: the user supplies their own key under their own agreement with Anthropic (Commercial
  Terms, S073); the package ships no key, no key file and no account data (key-file name patterns are forbidden
  in a package). Network use stays opt-in with consent (provider operations guide).
- LM Studio and a local Qwen model: user-installed applications and weights; nothing is shipped or downloaded by
  MidiGenesis. The local GGUF file used on this host (S172) carries no license metadata. Owner decision OD-5
  (2026-11-30): name the model as a tested example. The official model card (S201,
  https://huggingface.co/Qwen/Qwen3.8-27B, read once) states apache-2.0; the provider guides now say any
  OpenAI-compatible local server works and that `qwen/qwen3.8-27b` in LM Studio was tested (MG-128, MG-181), with
  that license and the link.

## 5. SBOM

`mg_repo_check sbom --package <stage>` maps every shipped file to a license (0 unresolved on the MG-299
staged Release install, see `.autonomy/evidence/MG-299/staged-package/`). The checker cross-checks the SBOM's
`./package/` files against the package manifest from `cmake/check_package.cmake` (present, same SHA-256, license not
NOASSERTION).

## Open owner decisions

These need the owner (and counsel where noted); each blocks public distribution.

None at present. OD-3 was decided on 2026-12-01 (below); OD-4 keeps distribution on hold.

## Decided owner decisions

Decided by the owner on 2026-11-30 (OD-3 on 2026-12-01) (record: `.autonomy/evidence/MG-299/owner-decisions/owner-decisions-2026-11-30.md`).

- **OD-1** evidence lost 2026-12-12; LGPL corresponding-source mechanism for Qt 6.11.1 and FFmpeg n7.1.3 (claim DC-05): **written offer**, in
  the notices and checked element by element. Counsel review is still advised before public release. (MG-133 owner
  action 3.)
- **OD-2** evidence lost 2026-12-12; Visual C++ runtime redistribution (claim DC-06): **verify, then ship**; verified against the official
  Visual Studio 2026 distributable-code list (S200) and the byte-identical provenance of the 8 CRT DLLs. (MG-133
  owner action 5.)
- **OD-4** Publication of a binary package and the `v0.1.0` tag (claim DC-18, MG-135): **hold for now**; no tag, no
  release, no publication. Revisit after MG-301, the clean Windows Sandbox install test (DC-17) and OD-1/OD-2; OD-3
  must also be closed (closed 2026-12-01, below). Distribution stays on hold.
- **OD-3** evidence lost 2026-12-12; Qt third-party attribution completeness (claim DC-15), decided by the owner on 2026-12-01: **"Generate
  full page"**. `share/midigenesis/licenses/Qt-third-party-attributions.html` is generated as the last install step
  by `mg_repo_check qt-attribution generate` from the deployed release tree and the Qt documentation installed with Qt (no
  download): every shipped Qt DLL and plugin with its Qt module (including the optional Qt OpenGL / OpenGLWidgets
  that MG-429 links) and every third-party component that the documentation lists for those modules, with the
  copyright notices and full license texts. This closes the 2026-11-30 gap (the overview copy carried names and
  license names only). An unmapped Qt DLL or plugin stops the install; `check_package.py` and CTest
  `governance.qt_attribution` refuse a shipped Qt DLL or plugin that the page does not cover. Record:
  `.autonomy/evidence/MG-579/packaging-follow-up/` (`owner-decisions-2026-12-01.md`, `od3-qt-attribution.log`).
  Same day, owner: **"Add both tools, keep DLLs"**: the package also ships `midigenesis_ws` (workspace CLI) and
  `midigenesis_mcp` (MCP server) with their Qt dependencies, and keeps the app-local VC++ runtime (OD-2).
- **OD-5** evidence lost 2026-12-12; Local-model naming and license wording (claim DC-19): **name as a tested example**; `qwen/qwen3.8-27b` in
  LM Studio, license as stated on the official model card (Apache-2.0, S201) with a link.

## Clean Windows install procedure (pending human validation)

Status: **pending** (claim DC-17). Not performed by the agent; it needs an interactive Windows session and the
owner's observation. Never report it as passed without the evidence log below.

Prerequisites: Windows 11 Pro/Enterprise with the optional feature "Windows Sandbox" enabled (or a fresh Windows
11 VM without Visual Studio, Qt, Python or the VC++ redistributable), and the package
`build/windows-msvc/package/MidiGenesis-<version>-win64.zip` (see `docs/guides/build.md`) built from the commit under test with
`cmake --build --preset windows-msvc-release` and `cpack --config build/windows-msvc/CPackConfig.cmake -C Release`.

1. On the host, record the ZIP SHA-256: `Get-FileHash MidiGenesis-<version>-win64.zip`.
2. Create `mg-sandbox.wsb` mapping only the folder that holds the ZIP, read-only, with networking disabled:
   `<Configuration><Networking>Disable</Networking><MappedFolders><MappedFolder><HostFolder>C:\mg-release</HostFolder><ReadOnly>true</ReadOnly></MappedFolder></MappedFolders></Configuration>`.
3. Start the sandbox; copy the ZIP to the sandbox desktop and confirm the same SHA-256.
4. Extract it (Explorer "Extract all"). Confirm no prompt to install anything appears.
5. In PowerShell inside the sandbox: `.\MidiGenesis\bin\midigenesis.exe --version` and
   `.\MidiGenesis\bin\midigenesis.exe catalog` (exit code 0 each).
6. Start `MidiGenesis\bin\midigenesis_studio.exe` by double-click; confirm the main window opens, create a project,
   generate a piece with the default (oscillator) preview, play it, export MIDI, close the studio.
7. Confirm no network prompt appeared and no FluidSynth, projectM or model is requested (they are optional).
8. Save a log `clean-install-<date>.md` with: Windows edition and build, sandbox or VM, ZIP SHA-256, each command
   and exit code, observations, screenshots optional; put it under `.autonomy/evidence/MG-299/clean-install/` and
   only then change DC-17 to `verified` citing that log.
