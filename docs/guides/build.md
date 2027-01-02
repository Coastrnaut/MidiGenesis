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

```powershell host=windows
git clone <repository-url> MidiGenesis
cd MidiGenesis
cmake --preset windows-msvc            # Visual Studio 2026
# or: cmake --preset windows-msvc-vs2022
```

Configure should print `MidiGenesis: using Qt <version> at <path>`. If it does not, see
[troubleshooting](troubleshooting.md#qt-not-found-at-configure).

## 3. Build and test

```powershell host=windows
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

To measure the program itself, run `cmake -DQUICK=ON -P cmake/perf_gate.cmake`: it runs the benchmarks of the Release build
and compares them with the recorded baselines (`QUICK=ON` is a short trial; its values do not count).

Build speed options (parallel compile, an opt-in compiler cache) are described in the
[full build guide](#reference-build-test-install-and-package-windows-11-x64).

## 4. Qt-free core proof (optional)

```powershell host=windows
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

```powershell host=windows
cmake --build --preset windows-msvc-release
cmake --install build/windows-msvc --config Release --prefix C:\MidiGenesis   # use an absolute path
C:\MidiGenesis\bin\midigenesis.exe --version                                  # midigenesis 0.1.0 commit ...
```

Layout: `bin\` (executables, DLLs, `qt.conf`, `extensions\sample_extension\`), `plugins\` (Qt plugins),
`share\midigenesis\` (LICENSE, README, THIRD_PARTY_NOTICES, `licenses\`).

ZIP package (no installer and no code signing):

```powershell host=windows
cpack --config build/windows-msvc/CPackConfig.cmake -C Release
# -> build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip
```

To check an install tree or a ZIP:

```powershell host=windows
cmake -DMG_PKG_PREFIX=C:\MidiGenesis -P cmake/check_package.cmake
cmake -DMG_PKG_ZIP=build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip -P cmake/check_package.cmake
```

The package check also fails when a shipped Qt DLL or plugin is not covered by the attribution page. When Windows can't start a
program of the package, the check gives the status and names the missing DLL where it can. A launch on a
clean Windows machine without Qt or Visual Studio has not been verified yet, and no release has been published.
Launch smoke tests and the other package-check options are in the [full build guide](#reference-build-test-install-and-package-windows-11-x64).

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

```sh host=linux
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

## Reference: Build, test, install and package (Windows 11 x64)

This walkthrough starts from a clean Windows 11 x64 machine. Every command below was run on the reference
host, and its exit code is noted where it matters. The only supported target is native Windows x64 with
MSVC. WSL, MinGW and 32-bit Qt kits are not supported, and configure refuses them (ABI check, MG-003).

### 1. Prerequisites

| Tool | Version | Notes |
|---|---|---|
| Visual Studio | 2026 (generator `Visual Studio 18 2026`) or 2022 (`Visual Studio 17 2022`) | Workload *Desktop development with C++* (MSVC x64, Windows SDK) |
| CMake | 3.25 or newer | The copy bundled with Visual Studio works |
| Qt | 6.5 or newer, kit `msvc2022_64` (or newer `msvc20xx_64`) | Modules: Core, Gui, Widgets, Network, Multimedia, Sql, Test, Concurrent (Qt Multimedia is an add-on in the Qt installer); optional OpenGL and OpenGLWidgets for the accelerated piano roll (MG-429). Groups: [release and packaging](../lab/engineering/release/packaging.md#3-qt-modules) |
| Python | 3.10 or newer, **optional** for building, **required for packaging** | Development tests (ledger validator, independent oracles, package check) and the install step that generates the Qt third-party attribution page. The installed product never needs Python |
| Qt documentation | same version as the Qt kit (`C:\Qt\Docs\Qt-<version>`), **required for packaging** | Source of the per-module attribution pages (owner decision OD-3); without it install warns and the package check fails |
| Git | any | |

The reference host used Qt 6.11.1 `msvc2022_64` and Python 3.12.

Configure finds Qt in this order ([cmake/MidiGenesisQt.cmake](../../cmake/MidiGenesisQt.cmake)):

1. `CMAKE_PREFIX_PATH` or `Qt6_DIR` (set it in your own `CMakeUserPresets.json` or on the command line).
2. The `QTDIR` or `MIDIGENESIS_QT_DIR` environment variable.
3. The Qt installer's default root `C:\Qt\6.*\msvc20*_64`. The highest version wins.

### 2. Get the source and configure

```powershell host=windows
git clone <repository-url> MidiGenesis
cd MidiGenesis
cmake --preset windows-msvc            # Visual Studio 2026
# or: cmake --preset windows-msvc-vs2022
```

Configure should print `MidiGenesis: using Qt <version> at <path>`. If it does not, see
[troubleshooting](troubleshooting.md#qt-not-found-at-configure).

### 3. Build and test

```powershell host=windows
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
cmake --build --preset windows-msvc-release -j 24
ctest --preset windows-msvc-release
```

For Visual Studio 2022, use `windows-msvc-vs2022-debug` and `windows-msvc-vs2022-release` for both build
and test. CI builds only the Qt-free core with Visual Studio 2022 (`windows-msvc-core-vs2022`); the full
`windows-msvc-vs2022` preset is not run in CI.

On the reference host the Release suite registers about 1,260 tests (`ctest --preset windows-msvc-release -N`,
2026-12-04). Qt tests run with `QT_QPA_PLATFORM=offscreen`, so no window opens. The test runners
(`mg_qt_tests`, `mg_studio_tests`) are also headless when started directly from a shell: without
`QT_QPA_PLATFORM` they use `offscreen` (an explicit value is respected), without `QT_PLUGIN_PATH` they use the
configured Qt plugins folder, and a fatal Qt error is printed to stderr with a non-zero exit instead of a dialog
(`governance.qt_tests_headless`). Python-based tests are skipped
when Python is not installed.

Tests never reach a real model or your stored keys: CTest sets `MG_NO_LIVE_CALLS=1`, and `mg_core_tests`, `mg_qt_tests` and
`mg_studio_tests` set it themselves when started directly. Only the exact value `0` turns this off, and the runner says so;
any other value counts as `1`. `mg_core_tests --live-call-guard` prints the state. With the guard on, only stored keys whose
name starts with `MidiGenesis/test/` can be read, written or deleted.

Build outputs (multi-config, `build/windows-msvc/<Config>/`):

| File | Purpose |
|---|---|
| `build\windows-msvc\Release\midigenesis.exe` | Command-line tool |
| `build\windows-msvc\Release\midigenesis_studio.exe` | Qt studio |
| `build\windows-msvc\Release\midigenesis_ws.exe` | Workspace command line (Qt Core + Qt Sql, no window) |
| `build\windows-msvc\Release\midigenesis_mcp.exe` | MCP stdio server (Qt-free) |
| `build\windows-msvc\Release\midigenesis_ws_mcp.exe` | Workspace MCP stdio server, bound to one song workspace |
| `build\windows-msvc\Release\midigenesis_visualhost.exe` | Optional visualiser host (loads a libprojectM you install yourself) |
| `build\windows-msvc\Release\sample_extension.exe` | Sample out-of-process extension |

The build tree does not contain Qt DLLs. CTest adds Qt to `PATH` only for the tests. Before you run the
studio from the build tree, put Qt on `PATH` for the session, or use the installed package (section 5),
which ships Qt:

```powershell
$env:PATH = "C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"   # adjust to your Qt kit
.\build\windows-msvc\Release\midigenesis_studio.exe
```

The CLI does not use Qt and runs from the build tree as is.

#### Build speed options (MG-639)

All three are on by default, change no compiled output and can be turned off at configure time.

- **Parallel compile within a project** (`MIDIGENESIS_VS_PARALLEL_COMPILE`, default `ON`, Visual Studio generators
  only). With the Visual Studio generators, `cmake --build -j N` builds N projects at once, but each project compiles
  its files one after another. `mg_core` alone has about 400 sources and every target depends on it. The option turns
  on MSBuild's Multi-ToolTask (`UseMultiToolTask`), which compiles the files of one project in parallel.
  `EnforceProcessCountAcrossBuilds` keeps one limit on compiler processes across all projects and MSBuild instances on
  the machine. The limit is the number of logical processors, or `-DMIDIGENESIS_VS_COMPILE_PROCESSES=<n>` (agents on
  the shared host use 8, matching `-j 8`).

  This is used instead of `/MP` because each source file still gets its own compiler process with the same options,
  so the result is the same with or without a compiler cache. With a shared `/Zi` PDB (Debug), MSBuild adds `/FS`
  itself; that serializes PDB writes and does not change the generated code. `/MP` combined with `/m` would also
  oversubscribe the CPU. Ninja already compiles per file in parallel, so the option does nothing there.
  `build.parallel_compile` checks the generated `mg_core` project.
- **Compiler cache** (opt-in: `MIDIGENESIS_SCCACHE`, default `OFF`). Turn it on with `-DMIDIGENESIS_SCCACHE=ON`, or
  set the environment variable `MIDIGENESIS_SCCACHE=ON` before the build tree is first configured (an explicit cache
  value wins over the environment). Without the opt-in nothing changes. With it, if `sccache` is already installed
  (found on `PATH`, or at a path you give with `-DMG_SCCACHE_PROGRAM=<path>`), configure uses it as the compiler
  launcher. The build never downloads, installs or runs it at configure time; if it is absent, nothing changes
  either. `MIDIGENESIS_COMPILER_CACHE=OFF` (default `ON`) is a kill switch that wins over the opt-in. CMake supports
  compiler launchers only with the Ninja and Makefile generators. With the Visual Studio presets, the gate and CI,
  configure therefore reports the cache without using it. The MSBuild route of replacing `cl.exe` through
  `CLToolExe`/`CLToolPath` is deliberately not used: MSBuild's file tracking would not see the headers that the
  sccache server reads, so a later header change would not rebuild the files that include it. Cached builds need
  Ninja. Point the environment variable `SCCACHE_DIR` at one shared folder, for example `.sccache` in the main
  checkout (gitignored), so that all slots and the gate worktree share one cache. sccache reads it at build time, and
  configure reports it. Configure prints `MidiGenesis: compiler cache <status>`, and `MG_COMPILER_CACHE_STATUS` in
  `CMakeCache.txt` holds one of these statuses:

  - `not-requested`: `MIDIGENESIS_SCCACHE` is not on (the default).
  - `disabled`: the kill switch `MIDIGENESIS_COMPILER_CACHE` is off.
  - `user-launcher`: you set `CMAKE_CXX_COMPILER_LAUNCHER` yourself; it is kept.
  - `absent`: no `sccache` was found.
  - `unsupported-generator`: `sccache` was found, but the generator cannot use a launcher.
  - `active`: `sccache` is the C and C++ compiler launcher.

  When the cache is active with MSVC, Debug and RelWithDebInfo use embedded `/Z7` debug information, unless you set
  `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT`. A shared `/Zi` PDB cannot be cached. Release has no debug information and is
  unaffected. To use the cache, configure from a Developer PowerShell with `-G Ninja`. `build.compiler_cache` tests
  each decision, using a labelled stub program in place of a real `sccache`. `build.sccache_optin` tests the opt-in
  (default off, the cache variable and the environment variable, absent program, Visual Studio). It also checks that
  the configured tree has no compiler launcher and no MSBuild `Directory.Build.props` unless the cache is active.
  CI is the only place that downloads sccache. It uses the `windows-msvc-ci-ninja` presets (Ninja Multi-Config,
  configured inside a `vcvars64` developer environment) with a pinned, checksum-verified sccache. Its
  cache folder travels from run to run as an artifact (`cmake/ci_compiler_cache.cmake`). A Windows run is estimated
  at about 2 h 45 min without that cache and 1 h 25 min to 2 h with it; no run has shown this yet. See
  [Regression and CI](#regression-and-ci). The same presets work locally from a Developer
  PowerShell if you install sccache yourself.
- **Qt code generation only where needed**. `qt_standard_project_setup()` turns `AUTOMOC` and `AUTOUIC` on everywhere.
  With the Visual Studio generators, every target that has them also gets two helper projects
  (`<target>_autogen`, `<target>_autogen_timestamp_deps`). The following never get code generation:

  - targets that link no Qt (`cmake/MidiGenesisAutogen.cmake`);
  - test programs, unless they ask for it with `set_target_properties(<name> PROPERTIES AUTOMOC ON)` after
    `mg_test_program` (`mg_add_qtest` already does);
  - the three test runners.

  Configure stops, naming the program and the fix, if a Qt test program without `AUTOMOC` has a meta-object macro or
  includes a generated `.moc` or `ui_` file (`build.autogen_guard`).

To compare build times, use
`cmake -DPRESET=<windows-msvc|windows-msvc-core> -DBINARY_DIR=<new dir> -DLABEL=<name> -DOUT_DIR=<dir> -P cmake/build_timing.cmake`. It times configure, a clean build, a no-op build, three incremental
builds (after touching a test source, a core source and `include/midigenesis/mgl/ast.h`), the test listing and the
test run in a fresh directory, with `-j 8` by default, and writes `<dir>/<name>.json` plus one log per step. Other
options (`STEPS`, `JOBS`, `SOURCE_ROOT`, `CONFIG`, `TARGET`, `CONFIGURE_ARGS`, the touch files, `STEP_TIMEOUT`) are
listed in the script's header. It is a portable CMake script, so it no longer records the host CPU load or the number
of concurrent compiler processes during a step (both need operating-system APIs), and it sets no priority of its own:
the programs inherit the caller's priority, so start it at below-normal priority while a gate runs (for example
`start /belownormal /wait /b cmake ... -P cmake/build_timing.cmake` from a Command Prompt).

### 4. Qt-free core proof (optional)

```powershell host=windows
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug
```

This builds `mg_core`, the CLI and the core tests with `MIDIGENESIS_BUILD_QT=OFF`. It proves that the
composition core never links Qt (MG-009).

Day-to-day work does not need this build (build change B6): two fast guards keep the contract checked in the main
tree. At configure time, `cmake/MidiGenesisQtFreeGuard.cmake` walks the whole link closure of `mg_core` (direct,
interface, imported and generator-expression links) and stops with an error naming the chain if any Qt target or
network library (Winsock, WinHTTP, WinINet, Qt Network, libcurl, OpenSSL and similar) is reachable; `build.qt_free_core_guard`
configures a scratch project with fake link graphs to prove that it fires. The test `governance.qt_free_core`
(`mg_repo_check qt-free-core`) refuses any Qt or network `#include` in the `mg_core` sources (every module
in `MG_CORE_MODULES` of `src/CMakeLists.txt`) and in `include/midigenesis/` except `qt/`, `gui/` and `workspace_qt/`;
`governance.qt_free_core_selftest` plants such includes in a temporary copy and expects each to be refused. The full
Qt-free core build and its tests still run in every regression gate (Release core build) and in CI (also the Debug core
build).

### 5. Install and package

Install puts the CLI, the studio, the workspace CLI `midigenesis_ws`, the MCP server `midigenesis_mcp`, the
workspace MCP server `midigenesis_ws_mcp`, the optional visualiser host `midigenesis_visualhost` (it loads a
libprojectM that you install yourself; none is shipped), the Qt runtime (via windeployqt, one deployment step for the
studio and one for each Qt tool), the app-local VC++ runtime (owner decision OD-2), the sample
extension and the notices under one prefix. The last install step generates
`share\midigenesis\licenses\Qt-third-party-attributions.html` from the deployed tree (owner decision OD-3,
2026-12-01, "Generate full page"): every third-party component that the Qt documentation lists for each shipped Qt
module and plugin, with copyright notices and full license texts (`mg_repo_check qt-attribution generate`, run by
`cmake/qt_attribution.cmake`; no Python needed). A Qt DLL or plugin that the tool cannot map stops the install, so a
new module always gets a license review:

```powershell host=windows
cmake --build --preset windows-msvc-release
cmake --install build/windows-msvc --config Release --prefix C:\MidiGenesis   # use an absolute path
C:\MidiGenesis\bin\midigenesis.exe --version                                  # midigenesis 0.1.0 commit ...
```

Layout: `bin\` (executables, DLLs, `qt.conf`, `extensions\sample_extension\`), `plugins\` (Qt
plugins), `share\midigenesis\` (LICENSE, README, THIRD_PARTY_NOTICES, `licenses\`).

ZIP package (no installer and no code signing):

```powershell host=windows
cpack --config build/windows-msvc/CPackConfig.cmake -C Release
# -> build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip
```

To check an install tree or a ZIP (CMake and the Release build of `mg_repo_check`; no Python):

```powershell host=windows
cmake -DMG_PKG_PREFIX=C:\MidiGenesis -P cmake/check_package.cmake
cmake -DMG_PKG_ZIP=build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip -P cmake/check_package.cmake
# add -DMG_PKG_LAUNCH=ON to smoke-start the CLI, midigenesis_ws, midigenesis_mcp, midigenesis_ws_mcp,
# midigenesis_visualhost (usage, exit 2) and the studio with a PATH holding only bin\ and System32; add
# -DMG_PKG_NO_GUI=ON as well to skip the studio smoke test (it shows a window); -DMG_PKG_MANIFEST=OUT.json writes the report
build/windows-msvc/Release/mg_repo_check.exe qt-attribution check --package C:\MidiGenesis --qt-docs C:\Qt\Docs\Qt-6.11.1
```

The package check also fails when a shipped Qt DLL or plugin is not covered by the attribution page. Publication
stays on hold (owner decision OD-4): no tag, no release.

On the reference host, install, cpack and the package check of the prefix all exited 0 (`problems: 0`). A
launch on a clean Windows VM without Qt or Visual Studio has not been done yet (MG-123 real-validation
pending).
Package contents, legal holds and the owner-only clean-VM checks: [release and packaging](../lab/engineering/release/packaging.md).
No release has been published (owner decision OD-4: hold).

### 6. Repository checks (contributors)

```powershell
build/windows-msvc/Release/mg_ledger.exe validate          # ledger invariants (mg_ledger: tools/ledger, built by the Release build)
build/windows-msvc/Release/mg_ledger.exe evidence --check  # docs/lab/engineering/reports/feature-evidence.md is up to date
build/windows-msvc/Release/mg_ledger.exe premerge check    # before a merge: stale gated specs, open checklist items
build/windows-msvc/Release/mg_ledger.exe generated-files check  # generated files equal their regeneration
```

Repository and documentation checks move into one portable C++20 program, `mg_repo_check` (`tools/repo_check/`,
built with the normal presets, never installed). Each check is a subcommand registered under its CTest name with
`mg_add_repo_check` (`cmake/MidiGenesisRepoCheck.cmake`); `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
runs them. `mg_repo_check list` names the subcommands and `mg_repo_check self-test` runs the shared helper tests. A new
repository check is a `mg_repo_check` subcommand (one file in `tools/repo_check/checks/`, its registration in
`tests/repo_check/batches/`, its parity record in `tests/repo_check/parity/`), never a new `scripts/*.py`; the
experiment pipeline `scripts/experiments/` stays Python. `governance.r6_no_python_tooling` (MG-869) fails on any Python or
PowerShell file outside the allowed places listed in [scripts/README.md](../../scripts/README.md).

The engineering runners are CMake scripts: the batch gate `cmake --workflow --preset gate` (or
`cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -P cmake/gate.cmake`), the warm build slots
`cmake -DSLOT=N -DBRANCH=<branch> -P cmake/agent_slot.cmake` (default pre-merge check `mg_ledger premerge`), and the machine-wide build token
`cmake -DMODE=try -P cmake/build_token.cmake -- <full build or full ctest command>` (at most 5 at once; exit 2 when all
tokens are taken). From PowerShell:
`cmake -DMODE=try -P cmake/build_token.cmake -- cmd /c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"`; from Git Bash write `cmd //c` (Git Bash rewrites `cmd /c` into a path,
so nothing runs and the token step exits 0). On Windows the wrapper runs the command through `mg_job_run`
(tools/job_run) in a kill-on-close job, so killing the wrapper (for example with `timeout`) also ends the ctest or cmake
it started, and when the command ends any process it left behind (such as a `start /b` child) is ended too, except
the shared compiler servers sccache and mspdbsrv; until `mg_job_run` is built the command runs directly and the wrapper prints a status line.
The runner also turns off modal error boxes before it starts the command (the tree inherits the mode), so a test that
fails to start under load (0xc0000142) ends with its status instead of an "Application Error" dialog; the gate runs its
test steps through the runner too, without a token. While a gate runs, agents get only 3 of the 5 tokens
(`MG_BUILD_TOKEN_GATE_SLOTS` changes the 3).

Build trees of finished or idle work folders take most of the disk space. One command lists them, each with its size and
the reason, and changes nothing:

```powershell host=windows
cmake -DACTION=builds -P cmake/agent_slot.cmake                # what would go and what stays
cmake -DACTION=builds -DDELETE=ON -P cmake/agent_slot.cmake    # remove the trees marked "would go"
```

A build tree goes when the branch of its work folder is merged into main and nobody used it for 2 hours, or when nobody
used it for 3 days (`-DMERGED_HOURS=2`, `-DIDLE_HOURS=72`, `-DBASE=main`). These stay: a tree whose work folder has
changed or unknown files or an unfinished merge, holds a build token, or has a program of the tree running; a tree with
songs that someone put there by hand, outside the folders the tests write (its line says "holds songs:" and names them); the main
checkout, the folder the command runs in, folders locked in Git, and folders with a protected name (listed at the top of
`cmake/idle_builds.cmake`; `-DPROTECT=name1,name2` adds more). An entry inside a tree with a protected name is neither
opened nor removed; the line then says how many such entries keep the folder. Only build trees are removed, never a work
folder or a branch. During a gate nothing is removed. Nothing starts this command by itself.

### 7. Research binary drop

The lead runs this after each merge to main, once the Release build of that commit is done, so research sessions
use one known, hashed build instead of probing worktrees:

```powershell host=windows
cmake -P cmake/lab_bin_drop.cmake           # add -DDRY_RUN=ON to see the plan without writing anything
```

It copies (never moves) `midigenesis`, `midigenesis_ws`, `midigenesis_mcp` and `mg_qt_tests` from
`build\windows-msvc\Release` to `out\lab-bin\<short-sha>\` (out\ is gitignored), with the Qt runtime from
`windeployqt --no-translations --no-compiler-runtime` (or `env.cmd`/`env.ps1` that put the Qt bin directory on
PATH when windeployqt is unavailable), the non-Qt DLLs the executables import from the build directory, and
`manifest.json` (commit, dirty flag ignoring `docs/lab/`, preset, UTC (coordinated universal time) time, sha256 of every exe and DLL, and the
output of `midigenesis catalog`, `midigenesis strategies` and `midigenesis_mcp --print-catalog`, or
`"unavailable"` with the error). `out\lab-bin\LATEST.txt` holds the newest short sha. The drop is refused (exit 2)
when an executable is missing or older than HEAD's commit time (`-DALLOW_STALE=ON` overrides) and keeps the newest
10 drops (`-DKEEP=N`). Other options: `-DBUILD_DIR`, `-DOUT`, `-DQT_BIN`, `-DNO_WINDEPLOYQT=ON`, `-DTIMEOUT` (seconds per
captured command).

## Reference: Composition campaigns (MG-129)

A campaign is a list of compose + evolve jobs that MidiGenesis runs one after another without supervision,
for example overnight. After every finished job it writes a checkpoint, so you can stop a campaign and
resume it later. Each run reports the wall time and CPU time it measured.

> **No overnight run has been performed.** The only real campaign recorded for MG-129 was short:
> 8 jobs, about 48 s of wall time in total, split into an interrupted run and a resume. Nothing here
> describes or extrapolates an overnight execution.

### Campaign file

```json
{
  "schema": "midigenesis.campaign",
  "version": 1,
  "name": "my campaign",
  "timeBudgetSeconds": 0,
  "evolution": {"population": 32, "generations": 12, "survivors": 12, "elites": 3,
                "diversityWeight": 0.3, "mutationRate": 0.8, "crossoverRate": 0.3, "stagnationLimit": 5},
  "jobs": [
    {"id": "trance-1", "preset": "progressive_trance", "seed": 2026, "evolutionSeed": 1},
    {"id": "jazz-1", "preset": "jazz", "seed": 17, "form": "a1:8,a2:8,b:8,a3:8", "evolutionSeed": 5}
  ]
}
```

- `id`: 1-64 characters from `[A-Za-z0-9._-]`, unique within the campaign. It is also the job's directory name.
- A job can give the shorthand fields `preset`, `seed`, `form`, `title` and `tempo`, or a full `request`
  object in the format of `generation_settings.json`. That format holds `seed`; remove it for a version 2 file.
- `evolutionSeed` (default 1) sets a job's songs: the evolution gives every candidate its own seed from it. A job's `seed`
  (its own field, also beside a `request` object, or `request.seed`) has no effect in a campaign (MG-4138). In a version 1 file, as in the example,
  it is accepted as before and the run says so: one line per job on standard error,
  `campaign note: job 'trance-1': seed 2026 has no effect; evolutionSeed 1 sets this job's songs (campaign version 1)`,
  and the same sentence in the report's `notes`. Resuming a version 1 campaign names every job, also one that gave no
  seed, because its copy `campaign.json` always holds the request seed; the resumed note names that seed.
- `"version": 2` is the same file without job seeds: a `seed` (anywhere in a job) is refused before anything
  is written (`campaign.seed_ignored`, exit 5, with a message that names evolutionSeed), and the copy `campaign.json` and
  each `result.json`, also one of a rejected job, hold no request seed. Any other version is refused (`campaign.bad_version`, exit 4).
- `weightProfile` (optional): the analysis weight profile used for scoring. The default is the job's preset.
- `timeBudgetSeconds`: the time limit for one session. When it is used up, no new job is started. A job
  that is already running is never cut short, and the first job of each session always runs.
- `theme` (optional, campaign or job; MG-671): `{"recurrenceCeiling": 0..1}`, the plan's upper bound on exact melodic
  recurrence. A job's `theme` overrides the campaign's. Without one there is no ceiling and the job's guard block says
  "no recurrence ceiling declared". Values outside 0..1 are refused (`campaign.bad_theme`, exit 5).
- `guard` (optional; MG-671): `false` runs the unguarded arm. It is written to the file only when false, so a
  campaign file without `theme` or `guard` keeps its configuration hash. The command line sets it with `--guard off`.
- Evolution has no time budget inside a job, so its results don't depend on machine speed.
  See `tests/fixtures/campaign_small.json` and `.autonomy/evidence/MG-129/real-campaign/campaign_input.json`.

### Run, interrupt, resume

```powershell
midigenesis campaign campaign.json --dir out\camp              # run all jobs
midigenesis campaign campaign.json --dir out\camp --max-jobs 3 # stop after 3 jobs in this session
midigenesis campaign --resume out\camp                         # finish the remaining jobs
```

Press Ctrl+C to stop: the song that is being made is finished, the running job is discarded, and the program says
`stopped after 3 of 10 jobs; continue with --resume out\camp` (exit code 130, MG-4674). A second Ctrl+C, or killing the process,
ends it at once. In every case the finished jobs stay, and on resume a discarded job is re-run from its evolutionSeed. Exit codes: 0 ok
(finished, or stopped by `--max-jobs` or the time budget, without a rejected job), 130 stopped with Ctrl+C, 2 usage,
3 I/O or missing campaign, 4 parse error, unsupported version or corrupt checkpoint, 5 validation error (including
`campaign.seed_ignored`) or config mismatch,
6 generation failure or a rejected job (MG-4180; the summary line and the `rejected` line on standard error tell them apart).

Output directory:

| File | Contents |
|---|---|
| `campaign.json` | Canonical copy of the config. Its SHA-256 is recorded in the checkpoint. |
| `checkpoint.json` | Schema `midigenesis.campaign-checkpoint` v1: `configSha256`, the completed jobs (best MIDI SHA-256, score, generations), per-session measurements, `integritySha256` |
| `jobs/<id>/best.mid` | The job's best candidate |
| `jobs/<id>/result.json` | Request, seeds, weight profile, score per generation, lineage of the best candidate; for a job rejected by the guard `status` "rejected", its `codes` and the guard block, and no song |
| `campaign_report.json` | Schema `midigenesis.campaign-report`: status, stop reason, this session, all sessions, totals, jobs, best job; `jobsRejected` and `rejected` (MG-4180) only when a job was rejected, and `notes` (MG-4138) only when there is a note (a version 1 job's seed, or any version 1 job after a resume) |

All files are written atomically (a temp file, then a rename). Resume refuses to continue in these cases:
- `campaign.json` no longer matches the checkpoint's config hash (`campaign.config_mismatch`). The same
  error applies when `runCampaign` is pointed at a directory that holds a different campaign.
- The checkpoint is truncated, edited, or has the wrong schema or version (`campaign.checkpoint_corrupt`).

### Campaign guard (MG-671)

Every candidate a job evaluates goes through one guard (`mg.campaign_guards.v1`). It measures exact recurrence: the
share of 4-note windows of the melody line, compared on exact pitch and on onset gaps snapped to a sixteenth-note
grid, that occur more than once (no transposition; durations are ignored because the humanizer varies them). A
candidate is flagged when that value is above the ceiling, or when a hard song-scope melody guard of
`mg.melody_guards.v1` fails. With the guard on (the default) a flagged candidate is rejected: it scores -1 inside the
search, so it is never selected, and nothing is repaired. A job whose best candidate is still flagged is rejected
(MG-4180): `jobs/<id>/result.json` gets `status` `rejected` with the guard codes and no song, the checkpoint keeps the
entry (a resume does not run it again), and the campaign goes on with the next job. The run then reports
`rejected=N`, names each rejected job with its codes and ends with exit 6. A job with no candidate at all still stops
the campaign (`campaign.job_failed`). With `--guard off` nothing is rejected.
`jobs/<id>/result.json` holds a `guard` block: `state`, `version`, `melodyGuards`, `ceiling`, `ceilingSource`
(`job`, `campaign` or `none`), `selected` (id, `exactRecurrence`, `overCeiling`, codes), `flagged[]` (evaluation
index, `exactRecurrence`, codes, `action` `rejected` or `recorded`; the first 64) and `flaggedTotal`. Staged
campaigns (MG-282) apply the same guard to their evolve and refine stages; a staged job whose final result is still
flagged ends `failed` with failure `guard_rejected` and is not a finalist. The bands are heuristic guards, not
judgements of musical quality.

Each job is deterministic. The best-candidate hashes of an interrupted-then-resumed campaign are the
same as those of an uninterrupted run. This is covered by `test_campaign` and was confirmed on the real
run (`determinism-check.json`).

### What is measured

- **In the engine** (`campaign_report.json`): wall seconds from a steady clock, and process CPU user and
  kernel seconds from `GetProcessTimes`. On other platforms the source is `std::clock`, which doesn't
  separate kernel time. Windows CPU times have a granularity of about 15.6 ms.
- **Externally** (`cmake/campaign.cmake`): the wall time of the whole CLI run, measured by the runner, plus the
  engine's own report (status, jobs and CPU totals) copied into the summary.

```powershell host=windows
cmake -DCONFIG=campaign.json -DDIR=build/camp -DMAX_JOBS=3 -DOUT_DIR=meas -DLABEL=phase1 -P cmake/campaign.cmake
cmake -DRESUME=ON -DDIR=build/camp -DOUT_DIR=meas -DLABEL=phase2 -P cmake/campaign.cmake
```

The runner writes `<label>-summary.json` and the CLI's stdout and stderr (`<label>-stdout.log`,
`<label>-stderr.log`), and exits with the campaign's exit code (1 if it stopped the campaign at its `TIMEOUT`, default
86400 s; 2 if it refused to start). It is a portable CMake script, so it no longer samples the process CPU percentage
or the working set once per interval and no longer reads GPU utilization through `nvidia-smi` (these need
operating-system APIs or an extra tool); the engine's CPU times in `campaign_report.json` remain. The MidiGenesis
engine runs on the CPU only, on a single thread, so a GPU reading was expected to be near zero anyway.

The recorded run below was measured with the earlier PowerShell runner, which also sampled CPU percentage, working
set and GPU readings; those columns are historical.

### Recorded short campaign (2026-11-30, Release build)

Evidence: `.autonomy/evidence/MG-129/real-campaign/`. This was 8 full-length jobs (8 presets, population 32,
up to 12 generations) on a 32-logical-processor machine with an Nvidia RTX A6000 graphics card.

| Run | Jobs | Wall s (script) | Process CPU s | CPU % of machine (sampled mean / max) | GPU util % (mean / max, device-wide) |
|---|---|---|---|---|---|
| phase 1, `--max-jobs 3` | 3 of 8 | 37.599 | 36.609 | 3.067 / 3.151 | 1.629 / 14 |
| phase 2, `--resume` | 5 (8 of 8 done) | 11.433 | 10.891 | 3.118 / 3.147 | 0 / 0 |
| uninterrupted reference | 8 of 8 | 48.936 | 47.406 | 3.073 / 3.167 | 0.13 / 6 |

One fully busy core on this machine is about 3.1 % of the machine. The best-candidate SHA-256 of all
8 jobs was identical between the interrupted+resumed run and the uninterrupted run.

## Regression and CI

Pin the candidate commit with `GATE_COMMIT`. The gate checks it out in its own worktree and hands over, once, to that
commit's `cmake/gate.cmake`, so the steps and filters are the candidate's. A commit whose gate script cannot take over (from
before MG-1285) is refused; start its gate from a checkout at that commit. The manifest's `build.gate_script_sha256` names
the script that ran (line ends read as LF), and `mg_repo_check gate-evidence` refuses new runs without it. Run the gate from a Developer PowerShell with the project's Qt and Ninja on PATH.

```powershell host=windows
$revision = git rev-parse HEAD
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-1000 -DGATE_PRESET_FAMILY=windows-msvc-ninja -DGATE_WORKTREE=ON -DGATE_COMMIT=$revision -P cmake/gate.cmake
```

Replace MG-1000 with the batch's evidence ID. The default gate configures, builds Release and runs the product
suite. The configure step checks the Qt-free link boundary. CI also builds the core independently. Full,
extended and registered-run checks are outside the product suite. Debug compilation runs in CI.

To show that a Ninja gate and a Visual Studio gate of the same commit give the same results (MG-1202), compare their run
folders. Each is a folder `.autonomy/evidence/<id>/<run>`.

```powershell host=windows
cmake -DPARITY_VS=<VS run folder> -DPARITY_NINJA=<Ninja run folder> -P cmake/gate_family_parity.cmake
```

It compares every test result, the pinned files and the golden tests, and writes `family-parity.txt` into the Ninja run
folder. `family-parity: PASS` (exit 0) means no difference. Both runs must be clean, of the same revision and with every step
at exit code 0. The Ninja gate was allowed only after a Visual Studio gate had passed with the Ninja presets in place: that was
gate G-R8-10 at 280442f82205e9a03d2c0e1e5ad5ff2babd1d645.

Check the revision, clean-tree flag, step results and log hashes in
`.autonomy/evidence/<id>/<run>/manifest.json`. Check skips and retries in the product log. Its `build` block (MG-3693)
records the compiler banner (`compiler_version`, `unknown` when it cannot be read), the Qt version, the preset, the
commit, `clean_tree` and the sha256 of every `.exe` and `.dll` in `build/<preset>/Release`. To check that a prototype
drop holds the binaries a gate tested, run
`cmake -DDROP=<MidiGenesis-tmp/build-proto-<sha>> [-DCOMMIT=<sha>] [-DEVIDENCE=<folder>] -P cmake/drop_match.cmake`
from the main checkout. It prints `match` (exit 0), `differs` with each file and both hashes (exit 1), `no gate` (exit 2)
or a refusal (exit 3). Only passed gate runs of the same commit count.
Start the studio of a drop or of a build slot, by hand or from a script, only with
`midigenesis_studio --profile <scratch folder>`. Without it the program uses your own settings, recent songs and stored
key.

Only record a feature when its required tests actually passed at that revision. Use `mg_ledger record` with the manifest and the
feature's test filter, then validate the ledger. Check hosted CI separately for the same commit. A cancelled job
gives no verdict. For a file move, use `mg_ledger registration-unchanged --base <pre-move-commit>` to check
the registered inputs. If an approved move changes spec references, record the old and new paths with
`mg_ledger repath`. Registered inputs cannot be repathed.

### Tests under load

- Measure work with `mg::test::threadCpuMs()` or a concurrent load probe. For actual responsiveness, repeat the
  measurement under the same bound. Wait for state changes with Qt's `QTRY_COMPARE_WITH_TIMEOUT` or
  `QTRY_VERIFY_WITH_TIMEOUT`. Keep production deadlines intact.
- Give tests private scratch directories. Use CTest `RESOURCE_LOCK` for shared resources and `PROCESSORS`
  for jobs that occupy several cores. `RUN_SERIAL` only serializes one CTest invocation.
- Clean up on failure too, including read-only files. C++ tests use `mgtest::ScopedTempDir` or
  `mgtest::cleanupTemp()`. Repository checks can use `TempTree` or the job driver's scratch directory when
  exiting between rounds. Python drivers can use `tempfile.TemporaryDirectory`. Use the build tree for CMake
  scratch files. Set `MG_KEEP_TEMP=1` only to debug a failure. It disables leak counting.
- Each run of a test program (`mg_core_tests`, `mg_qt_tests`, `mg_studio_tests`) has a temporary folder of its own,
  `mgt-<code>-<process>`, and removes it at the end. After a kill or crash, the next run of the same program removes the
  folder that was left; it never touches a folder that is in use or belongs to another program. With `MG_KEEP_TEMP=1` the
  folder stays and its path is printed.
- The test steps of a gate share one folder, `mgg-<time>`. It goes after a pass and stays after a failure; the output
  names it. A later gate removes it when nobody has used it for an hour. `-DGATE_PRUNE_TEMP=OFF` switches that off.
