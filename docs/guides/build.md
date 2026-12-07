# Build, test, install and package (Windows 11 x64)

This walkthrough starts from a clean Windows 11 x64 machine. Native Windows x64 with MSVC is the primary platform and
the only one for runs of record. MinGW and 32-bit Qt kits are not supported, and configure refuses them. Linux x64
(GCC or Clang) is a second development platform; see [Linux (second platform)](#6-linux-second-platform).

## 1. Prerequisites

| Tool | Version | Notes |
|---|---|---|
| Visual Studio | 2026 (generator `Visual Studio 18 2026`) or 2022 (`Visual Studio 17 2022`) | Workload *Desktop development with C++* (MSVC x64, Windows SDK) |
| CMake | 3.25 or newer | The copy bundled with Visual Studio works |
| Qt | 6.5 or newer, kit `msvc2022_64` (or newer `msvc20xx_64`) | Modules: Core, Gui, Widgets, Network, Multimedia, Sql, Test, Concurrent (Qt Multimedia is an add-on in the Qt installer); optional OpenGL and OpenGLWidgets for the accelerated piano roll |
| Python | 3.10 or newer, **optional** for building, **required for packaging** | Development tests and the install step. The installed product never needs Python |
| Qt documentation | same version as the Qt kit (`C:\Qt\Docs\Qt-<version>`), **required for packaging** | Source of the Qt third-party attribution page; without it install warns and the package check fails |
| Git | any | |

Configure finds Qt in this order:

1. `CMAKE_PREFIX_PATH` or `Qt6_DIR` (set it in your own `CMakeUserPresets.json` or on the command line).
2. The `QTDIR` or `MIDIGENESIS_QT_DIR` environment variable.
3. The Qt installer's default root `C:\Qt\6.*\msvc20*_64`. The highest version wins.

## 2. Get the source and configure

```powershell
git clone <repository-url> MidiGenesis
cd MidiGenesis
cmake --preset windows-msvc            # Visual Studio 2026
# or: cmake --preset windows-msvc-vs2022
```

Configure should print `MidiGenesis: using Qt <version> at <path>`. If it does not, see
[troubleshooting](troubleshooting.md#qt-not-found-at-configure).

## 3. Build and test

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
cmake --build --preset windows-msvc-release -j 24
ctest --preset windows-msvc-release
```

For Visual Studio 2022, use `windows-msvc-vs2022-debug` and `windows-msvc-vs2022-release` for both build and test.
Qt tests run with `QT_QPA_PLATFORM=offscreen`, so no window opens. Python-based tests are skipped when Python is not
installed.

The main build outputs are in `build\windows-msvc\Release\`: `midigenesis.exe` (command line), `midigenesis_studio.exe`
(Qt studio), `midigenesis_ws.exe` (workspace command line), `midigenesis_mcp.exe` and `midigenesis_ws_mcp.exe` (MCP
stdio servers), `midigenesis_visualhost.exe` (optional visualiser host) and `sample_extension.exe`.

The build tree does not contain Qt DLLs. Before you run the studio from the build tree, put Qt on `PATH` for the
session, or use the installed package (section 5), which ships Qt:

```powershell
$env:PATH = "C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"   # adjust to your Qt kit
.\build\windows-msvc\Release\midigenesis_studio.exe
```

The CLI does not use Qt and runs from the build tree as is.

### Measure build time

To compare build times, use `cmake -DPRESET=<windows-msvc|windows-msvc-core> -DBINARY_DIR=<new dir> -DLABEL=<name> -DOUT_DIR=<dir> -P cmake/build_timing.cmake`.
It times configure, a clean build, a no-op build, three incremental builds, the test listing and the test run in a
fresh directory, and writes `<dir>/<name>.json` plus one log per step. It is a portable CMake script, so it does not
record the host CPU load or the number of concurrent compiler processes during a step.

Build speed options (parallel compile, an opt-in compiler cache) are described in the
[full build guide](../lab/reference/guides/build.md).

## 4. Qt-free core proof (optional)

```powershell
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug
```

This builds `mg_core`, the CLI and the core tests with `MIDIGENESIS_BUILD_QT=OFF`. It proves that the composition
core never links Qt. Day-to-day work does not need this build: configure stops with an error if any Qt target or
network library is reachable from `mg_core`, and the test `governance.qt_free_core` refuses any Qt or network
`#include` in the core sources. See the [architecture overview](../architecture/README.md).

## 5. Install and package

Install puts the CLI, the studio, the workspace command line, both MCP servers, the optional visualiser host (it
loads a libprojectM that you install yourself; none is shipped), the Qt runtime, the app-local VC++ runtime, the
sample extension and the notices under one prefix. The last install step generates
`share\midigenesis\licenses\Qt-third-party-attributions.html`. A Qt DLL or plugin that the tool cannot map stops the
install, so a new module always gets a license review:

```powershell
cmake --build --preset windows-msvc-release
cmake --install build/windows-msvc --config Release --prefix C:\MidiGenesis   # use an absolute path
C:\MidiGenesis\bin\midigenesis.exe --version                                  # midigenesis 0.1.0
```

Layout: `bin\` (executables, DLLs, `qt.conf`, `extensions\sample_extension\`), `plugins\` (Qt plugins),
`share\midigenesis\` (LICENSE, README, THIRD_PARTY_NOTICES, `licenses\`).

ZIP package (no installer and no code signing):

```powershell
cpack --config build/windows-msvc/CPackConfig.cmake -C Release
# -> build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip
```

To check an install tree or a ZIP:

```powershell
cmake -DMG_PKG_PREFIX=C:\MidiGenesis -P cmake/check_package.cmake
cmake -DMG_PKG_ZIP=build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip -P cmake/check_package.cmake
```

The package check also fails when a shipped Qt DLL or plugin is not covered by the attribution page. A launch on a
clean Windows machine without Qt or Visual Studio has not been verified yet, and no release has been published.
Launch smoke tests and the other package-check options are in the [full build guide](../lab/reference/guides/build.md).

## 6. Linux (second platform)

Linux x64 is a second platform for development and continuous integration (owner decision of 2026-12-06). It uses dev
fixtures only, and the run of record stays on Windows. Linux builds are unverified until the `linux-ci` workflow
(`.github/workflows/linux-ci.yml`, Ubuntu, GCC, Release) passes on main.

| Tool | Version | Notes |
|---|---|---|
| GCC or Clang | as packaged by the distribution (no version pin) | C++20 |
| CMake | 3.29 or newer | The agent, gate and test scripts use `cmake_language(EXIT)`; configure stops below 3.29. Ubuntu 24.04's apt CMake is 3.28: install a newer one yourself (Kitware APT repository or the official release) |
| Ninja | any | The Linux presets use the Ninja Multi-Config generator |
| Qt | 6.5 or newer for Linux x64 (`gcc_64`/`linux_gcc_64` kit) | Same modules as on Windows. Older distribution packages (for example Qt 6.4) are too old |
| Python | 3.10 or newer, optional | Development tests |
| xkbcommon headers | `libxkbcommon-dev` (Debian/Ubuntu) | Qt 6 Gui needs the XKB development files at configure time; the other libraries Qt loads are listed in `.github/workflows/linux-ci.yml` |
| OpenGL headers | `libgl1-mesa-dev` (Debian/Ubuntu) | Qt6::OpenGL and Qt6::OpenGLWidgets (optional GPU piano roll) are found only with the GL development files; without them Qt may print a configure warning and the studio has only the software path |

Configure finds Qt through `CMAKE_PREFIX_PATH` or `Qt6_DIR`, the `QTDIR` or `MIDIGENESIS_QT_DIR` environment variable,
or a system Qt. Nothing is downloaded.

```sh
cmake --preset linux-gcc                       # or linux-clang
cmake --build --preset linux-gcc-release
QT_QPA_PLATFORM=offscreen ctest --preset linux-gcc-release
```

`cmake --preset` can exit 0 even when its generate step failed. Check that the output has no `CMake Generate step
failed` line and that `build/linux-gcc/build-Release.ninja` exists before building (the `linux-ci` workflow fails its
configure step on either).

The Qt-free core builds with `cmake --preset linux-gcc-core` and the `linux-gcc-core-release` build and test presets
(also `linux-clang-core`). Tests that check a Windows-only facility (for example Windows data protection or the Windows
job-object runner) carry the `windows_only` label and are reported as not run on Linux, with the reason in the test
property `MG_SKIP_REASON` (`ctest --preset linux-gcc-release -N -L windows_only` lists them). The Linux build compiles
with `-ffp-contract=off` and without fast-math or host-specific code generation, so dev-fixture outputs can be compared
with Windows (`core.r7_note_identity`).
