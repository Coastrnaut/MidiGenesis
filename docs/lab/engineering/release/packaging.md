# Release and packaging (MG-579)

MidiGenesis is a **research preview**. This document describes the native Windows x64 package as the build produces it
today, the Qt modules it uses, the legal holds that govern distribution and the checks that only the owner can run.

**Release: on HOLD.** Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01): no tag, no release and no publication
of a binary package without the owner's separate, explicit authorization. Nothing in this document is a release
announcement. The current engineering verdict per area is in the [release readiness report](../../../../tests/resources/generated/engineering/release/release-readiness.md)
(MG-571); the record of distribution claims and owner decisions is the
[packaging review](../licenses-review/packaging-review.md) (MG-299).

**2026-12-12: the evidence files named here are lost; the claims must be proven again before any release.** This
means the packaging evidence of MG-299 and MG-579; there is no backup. The eleven claims that used it, and what would
prove each one, are in the [claim register](../licenses-review/distribution-claims.json). `mg_repo_check distribution`
refuses a package until they are proven again, so that command in section 1 fails for now.

## 1. Building the package

The package is an install tree plus a ZIP made from it (no installer, no code signing). From a Release build:

```powershell
cmake --build --preset windows-msvc-release
cmake --install build/windows-msvc --config Release --prefix C:\MidiGenesis   # absolute path
cpack --config build/windows-msvc/CPackConfig.cmake -C Release                # -> build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip
cmake -DMG_PKG_ZIP=build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip -DMG_PKG_MANIFEST=build/zip-manifest.json -DMG_PKG_LAUNCH=ON -P cmake/check_package.cmake
build/windows-msvc/Release/mg_repo_check.exe sbom --package C:\MidiGenesis --out build/sbom.spdx.json
build/windows-msvc/Release/mg_repo_check.exe distribution --package C:\MidiGenesis --sbom build/sbom.spdx.json
```

`cmake/check_package.cmake` (with `-DMG_PKG_PREFIX=<dir>` for an install tree) runs `mg_repo_check check-package` and,
with `-DMG_PKG_LAUNCH=ON`, starts every program with a PATH holding only `bin\` and System32. The batch gate's
`package`, `package-check` and `zip-check` steps (`cmake/gate.cmake`) run the same commands. These replaced the former
Python scripts `check_package.py`, `sbom.py` and `distribution_check.py` (MG-856).

Install rules: `cmake/MidiGenesisInstall.cmake`. Qt runtime files are deployed by `qt_generate_deploy_app_script`
(windeployqt) with `--no-opengl-sw --no-system-d3d-compiler` and only the SQLite SQL driver (the other SQL drivers are
excluded). The Visual C++ runtime DLLs are added by `InstallRequiredSystemLibraries` (app-local, see OD-2).

## 2. Layout and contents

| Path | Contents |
|---|---|
| `bin\` | `midigenesis.exe` (command line), `midigenesis_studio.exe` (studio), `midigenesis_ws.exe` (workspace command line), `midigenesis_mcp.exe` (MCP server), `midigenesis_ws_mcp.exe` (workspace MCP server), `midigenesis_visualhost.exe` (optional visualiser host), Qt and VC++ runtime DLLs, `qt.conf`, `extensions\sample_extension\` |
| `plugins\` | Qt plugins deployed by windeployqt (platform, styles, image formats, multimedia, `sqldrivers\qsqlite.dll`) |
| `share\midigenesis\` | LICENSE (MIT), README, THIRD_PARTY_NOTICES, Qt/FFmpeg license texts, Qt third-party attribution page |

Never shipped (each a `not-shipped` claim in `docs/lab/engineering/licenses-review/distribution-claims.json`): FluidSynth and its libraries,
SoundFonts, libprojectM and presets, GLEW, model weights, API keys or key files, account data, raw provider
transcripts, `opengl32sw.dll`, `d3dcompiler_47.dll`, unused SQL drivers.

### Staged package check (2026-12-05)

**No evidence file of this check is kept** (searched 2026-12-12). The text below is the only record of it, and it proves no
claim. The same checks must be run again on a new package.

The Round 3 known gaps are closed. A package was staged from main `abe6b4e40` (Qt 6.11.1, MSVC x64) on the development
host and checked with the commands of section 1:

- **All six programs are installed** and start: `midigenesis.exe --version` and `catalog`, `midigenesis_ws.exe`,
  `midigenesis_mcp.exe` and `midigenesis_ws_mcp.exe` with `--version`, and `midigenesis_studio.exe --smoke-test` exit 0;
  `midigenesis_visualhost.exe` without arguments exits 2 (usage), as expected. The workspace command line and the MCP
  server ship since the owner decision of 2026-12-01 ("Add both tools, keep DLLs", recorded as a backlog item in the
  [Round 3 handoff](../rounds/round3/handoff.md), MG-581); the workspace MCP server and the visualiser host ship since
  the RP-178 audit (F8-04).
- **The optional OpenGL modules are deployed**: `Qt6OpenGL.dll` and `Qt6OpenGLWidgets.dll` are in `bin\`.
- Package check of the install tree and of the ZIP: 84 files, 109,107,152 bytes, 0 problems. The ZIP is 46,007,284
  bytes, SHA-256 `f8033076f2663a33636641252c873974f29f03ec87bf3b72cfc375eedc24d7d4` (local only, not published).
- SBOM: 13 packages, 1366 files, 0 unresolved. Distribution check: passes; it reports OD-4 as the remaining hold and
  the clean Windows install (DC-17) as pending human validation.

This is development-host evidence only, not clean-machine evidence (section 5 and the owner-only checks).

## 3. Qt modules

Qt 6.5 or newer, MSVC x64 kit; the development host uses Qt 6.11.1, the hosted CI workflow installs Qt 6.8.3. All
modules are used under LGPL-3.0 and deployed as separate, unmodified DLLs. Source of truth: `cmake/MidiGenesisQt.cmake`
(`MG_QT_COMPONENTS`), `src/gui/CMakeLists.txt` and `tests/CMakeLists.txt`; `mg_repo_check release-docs` (CTest
`governance.release_docs`) compares this table with them.

| Module | Group | Used for |
|---|---|---|
| `Qt6::Core` | shipped | every Qt target |
| `Qt6::Gui` | shipped | studio painting, accessibility |
| `Qt6::Widgets` | shipped | studio (Qt Widgets) |
| `Qt6::Network` | shipped | opt-in provider transport (Claude HTTPS, loopback LM Studio); off by default |
| `Qt6::Multimedia` | shipped | audio preview and device output (bundles Qt's FFmpeg libraries) |
| `Qt6::Sql` | shipped | song workspace store over SQLite (QSQLITE driver only) and library database |
| `Qt6::Concurrent` | shipped | background work off the UI thread |
| `Qt6::OpenGL` | optional | MG-429 accelerated layered-roll surface, linked only when the kit has it; software raster stays the full fallback |
| `Qt6::OpenGLWidgets` | optional | MG-429 `QOpenGLWidget` surface (same condition) |
| `Qt6::DBus` | optional | MG-989 Linux only: the freedesktop Secret Service credential store, linked when the Linux kit has it; never part of the Windows package |
| `Qt6::Test` | test-only | Qt Test based tests; never deployed |
| `Qt6::GuiPrivate` | test-only | accessibility tests that inspect private Gui state; never deployed |

## 4. Legal holds and owner decisions

From the [packaging review](../licenses-review/packaging-review.md); nothing new is decided here.

- **OD-1** Qt 6 and FFmpeg corresponding source (LGPL): a **written offer** in the notices, valid at least three years
  from the last distribution, for the exact versions shipped, at no more than the cost of distribution, requested
  through an issue in the GitHub repository https://github.com/Coastrnaut/MidiGenesis (no e-mail or postal address).
  Counsel review is still advised before any public release.
- **OD-2** Visual C++ runtime: **verify, then ship**. The 8 CRT DLLs are byte-identical to the Visual Studio redist
  folder and allowed by Microsoft's distributable-code list (S200). Microsoft recommends central deployment through the
  Visual C++ Redistributable package because app-local DLLs are not serviced by Windows Update (S971); shipping
  `vc_redist.x64.exe` instead is an option for the owner, not decided here.
- **OD-3** Qt third-party attribution completeness: decided by the owner on 2026-12-01, **"Generate full page"**. The
  install generates `share\midigenesis\licenses\Qt-third-party-attributions.html` from the deployed release tree and
  the Qt documentation installed with Qt: every shipped Qt DLL and plugin with its module (the optional OpenGL modules
  included) and every third-party component listed for those modules, with copyright notices and full license texts.
  An unmapped Qt DLL or plugin stops the install (CTest `governance.qt_attribution`).
- **OD-4** Publication of a binary package and the `v0.1.0` tag: **hold**. No tag, no release, no upload, no
  publication by automation; reaffirmed 2026-12-01.
- **OD-5** Local model: Qwen (`qwen/qwen3.8-27b` in LM Studio) is named as the **tested example** with its Apache-2.0
  model-card license (S201); nothing is downloaded or shipped by MidiGenesis.

The MIT license of the original code is unchanged.

## 5. Automated checks on the development host (not clean-machine evidence)

- The package check of the install tree and the ZIP, with every program started from a PATH holding only `bin\` and
  System32, passed on the development host for the package staged on 2026-12-05 (section 2; Qt and toolchain removed
  from PATH). That is not a clean machine.
- `mg_repo_check sbom --package` and `mg_repo_check distribution` (CTest `governance.sbom`, `governance.distribution`)
  were reported as passed for the same staged package, but no log is kept and this proves no claim; they must be re-run on a freshly staged package from the gated release commit
  before any release (last section).

## Owner-only checks

Separate from automation; none of these has been performed unless the ledger records real evidence. Procedures:
[owner validation guide](../../owner/owner-validation.md).

| Check | Script or procedure | Ledger sub-gate | State |
|---|---|---|---|
| Clean Windows VM install and launch of the ZIP (no Qt, Visual Studio, Python or VC++ redistributable) | `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1` (Hyper-V, no network adapter; try `-DryRun` first) | MG-123, MG-299, MG-135, MG-579 | owner-pending |
| Lighter manual alternative: Windows Sandbox with networking disabled (Pro, Enterprise or Education), extract the ZIP, start both executables | procedure "Windows Sandbox" below (S972) | MG-123 | owner-pending |
| Virtual hard power-off during workspace writes | `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1` (power-cycle step) | MG-351 | owner-pending |
| MIDI input and output devices (loopMIDI round trip, then a physical device) | `cmake -P cmake/owner/midi_device_check.cmake` | MG-521, MG-523 | owner-pending |
| GPU path at the physical console and over Remote Desktop | `cmake -P cmake/owner/gpu_console_check.cmake` | MG-429 | owner-pending |
| Speaker listening with the approved SoundFont | procedure in `docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md` | MG-294, MG-526 | owner-pending |
| Narrator and high contrast walkthrough | procedure in `docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md` | MG-540, MG-541 | owner-pending |
| Distribution rights sign-off (OD-3, counsel review of OD-1) | owner decision | MG-579 | owner-pending |

### Windows Sandbox (manual alternative to the clean VM)

Windows Sandbox needs Windows Pro, Enterprise or Education with virtualization enabled; each launch is a fresh Windows
without the host's installed software, and everything is discarded on close (S972). Turn networking off with a `.wsb`
configuration file (`<Networking>Disable</Networking>`) and map the folder holding the ZIP read-only. In the sandbox:
extract the ZIP, run `bin\midigenesis.exe --version` and `bin\midigenesis.exe catalog`, start
`bin\midigenesis_studio.exe --smoke-test` and `bin\midigenesis_studio.exe --smoke-roll --no-gl` (both exit 0; the second
opens the piano roll and draws it without OpenGL), then open the studio normally. `--no-gl` turns OpenGL off for one start and
also helps a person whose graphics driver is broken. Record what you saw with the date and the ZIP
SHA-256 under `.autonomy/evidence/MG-123/`. It proves that the ZIP starts on a pristine Windows without developer tools
or the VC++ redistributable; it does not prove other Windows editions or languages, power-loss behavior (use the
Hyper-V script) or anything about sound.

## Before any release (owner authorization first)

1. Owner authorizes a release (lifts OD-4); counsel review of OD-1 is still advised.
2. Staged package rebuilt from a gated commit; `cmake/check_package.cmake` with `-DMG_PKG_LAUNCH=ON`,
   `mg_repo_check sbom --package`, `mg_repo_check distribution` and the notices check re-run; re-verify the Microsoft
   distributable list (S200 is a living page).
3. Clean-VM check above recorded with real evidence.
4. Only then a tag and a release, created by the owner.
