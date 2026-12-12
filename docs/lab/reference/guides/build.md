# Build, test, install and package (Windows 11 x64)

> The public guide [docs/guides/build.md](../../../guides/build.md) is the maintained one. This longer lab copy is kept for its
> detail and sources; where the two differ, follow the public guide.

This walkthrough starts from a clean Windows 11 x64 machine. Every command below was run on the reference
host, and its exit code is noted where it matters. Native Windows x64 with
MSVC is the primary platform and the only one for runs of record. MinGW and 32-bit Qt kits are not supported, and
configure refuses them (ABI check, MG-003). Linux x64 is a second development platform (section 6 of the public guide).

## 1. Prerequisites

| Tool | Version | Notes |
|---|---|---|
| Visual Studio | 2026 (generator `Visual Studio 18 2026`) or 2022 (`Visual Studio 17 2022`) | Workload *Desktop development with C++* (MSVC x64, Windows SDK) |
| CMake | 3.25 or newer | The copy bundled with Visual Studio works |
| Qt | 6.5 or newer, kit `msvc2022_64` (or newer `msvc20xx_64`) | Modules: Core, Gui, Widgets, Network, Multimedia, Sql, Test, Concurrent (Qt Multimedia is an add-on in the Qt installer); optional OpenGL and OpenGLWidgets for the accelerated piano roll (MG-429). Groups: [release and packaging](../../engineering/release/packaging.md#3-qt-modules) |
| Python | 3.10 or newer, **optional** for building, **required for packaging** | Development tests (ledger validator, independent oracles, package check) and the install step that generates the Qt third-party attribution page. The installed product never needs Python |
| Qt documentation | same version as the Qt kit (`C:\Qt\Docs\Qt-<version>`), **required for packaging** | Source of the per-module attribution pages (owner decision OD-3); without it install warns and the package check fails |
| Git | any | |

The reference host used Qt 6.11.1 `msvc2022_64` and Python 3.12.

Configure finds Qt in this order ([cmake/MidiGenesisQt.cmake](../../../../cmake/MidiGenesisQt.cmake)):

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
[troubleshooting](../../../guides/troubleshooting.md#qt-not-found-at-configure).

## 3. Build and test

```powershell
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

### Build speed options (MG-639)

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
  configured inside a `vcvars64` developer environment) with a pinned, checksum-verified sccache and the GitHub
  Actions cache; see [Regression and CI](../../engineering/process/regression-and-ci.md). The same presets work locally from a Developer
  PowerShell if you install sccache yourself.
- **Qt code generation only where needed**. `qt_standard_project_setup()` turns AUTOMOC and AUTOUIC on everywhere.
  With the Visual Studio generators, every target that has them also gets two helper projects
  (`<target>_autogen`, `<target>_autogen_timestamp_deps`). The following never get code generation:

  - targets that link no Qt (`cmake/MidiGenesisAutogen.cmake`);
  - test programs, unless they ask for it with `set_target_properties(<name> PROPERTIES AUTOMOC ON)` after
    `mg_test_program` (`mg_add_qtest` already does);
  - the three test runners.

  Configure stops, naming the program and the fix, if a Qt test program without AUTOMOC has a meta-object macro or
  includes a generated `.moc` or `ui_` file (`build.autogen_guard`).

To compare build times, use `cmake -DPRESET=<windows-msvc|windows-msvc-core> -DBINARY_DIR=<new dir> -DLABEL=<name>
-DOUT_DIR=<dir> -P cmake/build_timing.cmake`. It times configure, a clean build, a no-op build, three incremental
builds (after touching a test source, a core source and `include/midigenesis/mgl/ast.h`), the test listing and the
test run in a fresh directory, with `-j 8` by default, and writes `<dir>/<name>.json` plus one log per step. Other
options (`STEPS`, `JOBS`, `SOURCE_ROOT`, `CONFIG`, `TARGET`, `CONFIGURE_ARGS`, the touch files, `STEP_TIMEOUT`) are
listed in the script's header. It is a portable CMake script, so it no longer records the host CPU load or the number
of concurrent compiler processes during a step (both need operating-system APIs), and it sets no priority of its own:
the programs inherit the caller's priority, so start it at below-normal priority while a gate runs (for example
`start /belownormal /wait /b cmake ... -P cmake/build_timing.cmake` from a Command Prompt).

## 4. Qt-free core proof (optional)

```powershell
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

## 5. Install and package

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

```powershell
cmake --build --preset windows-msvc-release
cmake --install build/windows-msvc --config Release --prefix C:\MidiGenesis   # use an absolute path
C:\MidiGenesis\bin\midigenesis.exe --version                                  # midigenesis 0.1.0
```

Layout: `bin\` (executables, DLLs, `qt.conf`, `extensions\sample_extension\`), `plugins\` (Qt
plugins), `share\midigenesis\` (LICENSE, README, THIRD_PARTY_NOTICES, `licenses\`).

ZIP package (no installer and no code signing):

```powershell
cpack --config build/windows-msvc/CPackConfig.cmake -C Release
# -> build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip
```

To check an install tree or a ZIP (CMake and the Release build of `mg_repo_check`; no Python):

```powershell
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
Package contents, legal holds and the owner-only clean-VM checks: [release and packaging](../../engineering/release/packaging.md).
No release has been published (owner decision OD-4: hold).

## 6. Repository checks (contributors)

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
PowerShell file outside the allowed places listed in [scripts/README.md](../../../../scripts/README.md).

The engineering runners are CMake scripts: the batch gate `cmake --workflow --preset gate` (or `cmake
-DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -P cmake/gate.cmake`), the warm build slots `cmake -DSLOT=N -DBRANCH=<branch>
-P cmake/agent_slot.cmake` (default pre-merge check `mg_ledger premerge`), and the machine-wide build token
`cmake -DMODE=try -P cmake/build_token.cmake -- <full build or full ctest command>` (at most 5 at once; exit 2 when all
tokens are taken). From PowerShell: `cmake -DMODE=try -P cmake/build_token.cmake -- cmd /c "start /belownormal /wait /b
cmake --build --preset windows-msvc-release -j 8"`; from Git Bash write `cmd //c` (MSYS rewrites `cmd /c` into a path,
so nothing runs and the token step exits 0). On Windows the wrapper runs the command through `mg_job_run`
(tools/job_run) in a kill-on-close job, so killing the wrapper (for example with `timeout`) also ends the ctest or cmake
it started, and when the command ends any process it left behind (such as a `start /b` child) is ended too, except
the shared compiler servers sccache and mspdbsrv; until `mg_job_run` is built the command runs directly and the wrapper prints a status line.
The runner also turns off modal error boxes before it starts the command (the tree inherits the mode), so a test that
fails to start under load (0xc0000142) ends with its status instead of an "Application Error" dialog; the gate runs its
test steps through the runner too, without a token. While a gate runs, agents get only 3 of the 5 tokens
(`MG_BUILD_TOKEN_GATE_SLOTS` changes the 3).

## 7. Research binary drop

The lead runs this after each merge to main, once the Release build of that commit is done, so research sessions
use one known, hashed build instead of probing worktrees:

```powershell
cmake -P cmake/lab_bin_drop.cmake           # add -DDRY_RUN=ON to see the plan without writing anything
```

It copies (never moves) `midigenesis`, `midigenesis_ws`, `midigenesis_mcp` and `mg_qt_tests` from
`build\windows-msvc\Release` to `out\lab-bin\<short-sha>\` (out\ is gitignored), with the Qt runtime from
`windeployqt --no-translations --no-compiler-runtime` (or `env.cmd`/`env.ps1` that put the Qt bin directory on
PATH when windeployqt is unavailable), the non-Qt DLLs the executables import from the build directory, and
`manifest.json` (commit, dirty flag ignoring `docs/lab/`, preset, UTC time, sha256 of every exe and DLL, and the
output of `midigenesis catalog`, `midigenesis strategies` and `midigenesis_mcp --print-catalog`, or
`"unavailable"` with the error). `out\lab-bin\LATEST.txt` holds the newest short sha. The drop is refused (exit 2)
when an executable is missing or older than HEAD's commit time (`-DALLOW_STALE=ON` overrides) and keeps the newest
10 drops (`-DKEEP=N`). Other options: `-DBUILD_DIR`, `-DOUT`, `-DQT_BIN`, `-DNO_WINDEPLOYQT=ON`, `-DTIMEOUT` (seconds per
captured command).
