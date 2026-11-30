# Packaging and licensing review (MG-299)

Review date: 2026-11-30. Scope: the Windows x64 ZIP package produced by `cmake/MidiGenesisInstall.cmake`
(MG-123), its SBOM (`scripts/sbom.py`, MG-133), the optional user-installed components (MG-294, MG-296) and the
external services the studio can use. This document records facts, obligations and open owner decisions. **It is
not legal advice.** It extends, and does not replace, the MG-133 register in [review-register.md](review-register.md).

Every distribution statement is a claim in [distribution-claims.json](distribution-claims.json) with exactly one
status: `verified` (evidence cited), `not-shipped` (forbidden file patterns, or an external service with nothing to
ship), `open-owner-decision` (listed below) or `pending-human-validation`. `python -I scripts/distribution_check.py`
refuses any other status, missing evidence, an uncovered dependency, a bundled optional asset, a missing or empty
license text, a stale notices file, an SBOM gap and a missing LGPL statement (CTest `governance.distribution`).

## 1. Qt (and FFmpeg) LGPL: relinking and corresponding source

Facts:

- Qt 6.11.1 (open-source installation; `C:\Qt\licenseInfo.txt` reports "License type [Opensource]") is used
  under LGPL-3.0-only. The Qt license file in the installation (S171) states that most of Qt is available under
  LGPLv3 and that some tools and add-ons are GPLv3 only; the studio uses only LGPL modules (Core, Gui, Widgets,
  Network, Multimedia, Sql, Concurrent; Svg plugins as deployed).
- Qt and the FFmpeg n7.1.3 libraries bundled by Qt Multimedia are shipped as separate, unmodified DLLs next to
  the executables; nothing is statically linked. A user can replace them with compatible builds (the LGPL-3.0
  section 4(d)(1) "suitable shared library mechanism"); the package already ships the LGPL-3.0/GPL-3.0 and
  LGPL-2.1 texts and Qt's third-party attribution page (MG-133 follow-up).
- LGPL-3.0 section 4(e) requires "Installation Information" only where GPL-3.0 section 6 would, i.e. when object
  code is conveyed in or with a User Product as part of transferring that product (S171). A downloadable ZIP is
  not conveyed with a device, and in any case running with a replaced DLL needs no keys, signatures or installer
  data (stated in the notices).
- Corresponding source: the notices name the exact versions and the upstream source locations
  (download.qt.io, code.qt.io for Qt's FFmpeg build scripts, ffmpeg.org). A written offer or a source mirror for
  the exact versions is **not** in place; choosing one is OD-1.

Change in MG-299: `THIRD_PARTY_NOTICES.md` now has the section "Qt and FFmpeg (LGPL): relinking and corresponding
source" with each statement the checker requires (dynamic linking, unmodified, replace/relink, versions, source
locations, the shipped license texts, and that the source mechanism is open as OD-1). The checker refuses notices
that claim a written offer is included while OD-1 is open.

## 2. Microsoft Visual C++ runtime

Facts: `InstallRequiredSystemLibraries` deploys `vcruntime140.dll`, `vcruntime140_1.dll`, `msvcp140*.dll` and
`concrt140.dll` (14.51) from `VC\Redist\MSVC\14.51.36231\x64\Microsoft.VC145.CRT`. The Visual Studio 18 Community
installation's `Licenses\1033\Redist.txt` (S170) contains only a pointer to the online distributable-code list
(`https://aka.ms/vs/18/redistribution`); that list could not be read in this offline pass, so the coverage of these
exact files is not verified here. Options are listed under OD-2.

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
  MidiGenesis. The owner states the Qwen model is Apache-2.0; the local GGUF file used on this host (S172) carries
  no license metadata, so that statement is not verified offline. How user docs name a model and its license is
  OD-5.

## 5. SBOM

`python -I scripts/sbom.py --package <stage>` maps every shipped file to a license (0 unresolved on the MG-299
staged Release install, see `.autonomy/evidence/MG-299/staged-package/`). The checker cross-checks the SBOM's
`./package/` files against the package manifest from `check_package.py` (present, same SHA-256, license not
NOASSERTION).

## Open owner decisions

These need the owner (and counsel where noted). None is resolved by this review; each blocks public distribution.

- **OD-1** LGPL corresponding-source mechanism for Qt 6.11.1 and FFmpeg n7.1.3 (claim DC-05). Options: (a) a
  written offer valid for at least three years, (b) a source archive of the exact versions published next to every
  binary release, (c) a commercial Qt license instead of LGPL. Counsel review advised. (MG-133 owner action 3.)
- **OD-2** Visual C++ runtime redistribution (claim DC-06). Options: (a) confirm, from the current Visual Studio 18
  distributable-code list, that the deployed CRT files may be redistributed with the application, or (b) stop
  deploying them and require the Microsoft `vc_redist.x64.exe` (users install it from Microsoft). (MG-133 owner
  action 5.)
- **OD-3** Qt third-party attribution completeness (claim DC-15): confirm that `Qt-third-party-attributions.html`
  (Qt's "licenses used in Qt" page) covers the deployed modules and plugins of the final release tree. (MG-133
  owner action 4.)
- **OD-4** Publication of a binary package and the `v0.1.0` tag (claim DC-18): requires OD-1..OD-3, the clean
  install (DC-17) and explicit owner authorization (MG-135).
- **OD-5** Local-model naming and license wording in user documentation (claim DC-19): whether to name a
  specific Qwen model and state its license, given that MidiGenesis neither ships nor downloads it.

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
