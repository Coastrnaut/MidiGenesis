# Architecture overview

What this is: the architecture overview for contributors: layers, dependency rules and the one service that changes a
song.
How to run it: nothing to run; the dependency rules are checked by the normal Release test suite (`ctest --preset
windows-msvc-release`).

This page is for contributors. It shows how MidiGenesis is put together: the layers, which way dependencies may
point, the one authority that changes a song, and how the rules are checked. Every rule here comes from a design
record (ADR) in [the architecture decisions](#reference-architecture-layers-portability-and-decisions) and from the machine-readable rule file
[dependency-rules.json](dependency-rules.json) in this folder.

## Layer picture

```
                +-------------------+      +----------------------+
  prompt/config |  midigenesis CLI  |      |  midigenesis_studio  |  Qt Widgets
                +---------+---------+      +----------+-----------+
                          |                           |
                          |                 +---------v-----------+
                          |                 |  mg_gui (widgets)   |
                          |                 +---------+-----------+
                          |                 +---------v-----------+
                          |                 | mg_qtsupport        |  Qt Core/Network/Sql/Multimedia:
                          |                 | (LLM client, library|  optional local LLM, SQLite library,
                          |                 |  DB, playback, jobs)|  audio device playback, job runner
                          |                 +---------+-----------+
                          v                           v
          +--------------------------------------------------------------+
          | mg_core (pure C++20, STL only — NO Qt, NO AI runtime, NO audio) |
          | core: time, score, json, random, validate, project            |
          | midi: SMF read/write/import                                    |
          | theory, generators, analysis, evolution, export (WAV/MusicXML) |
          +--------------------------------------------------------------+
  optional isolated workers (models, experimental generators) talk to mg_qtsupport over a
  versioned protocol; they are separate processes and never linked into mg_core.
```

Allowed dependency directions: `cli → core`, `gui → qtsupport → core`, tests → anything.
Forbidden: `core → Qt/AI/audio`, `cli → Qt`, `core → gui`.

## Layers

| Layer | Targets | May depend on |
|---|---|---|
| core | `mg_core`: core, midi, theory, generators, ai (contracts), analysis, evolution, export, mgl, orchestration, workspace, pianoroll, timeline, arrange, shell and composer | the standard library and `mg_platform` (`src/platform`, the code for one operating system): no Qt, no network headers |
| service | `mg_qtsupport`: provider transport, credentials, network policy, workers, playback, library, extensions | core |
| tool service | `mg_mcp`, `midigenesis_mcp`: MCP stdio server, no listening socket by default | core only; never the service, the studio or Qt |
| storage | `mg_workspace_qt`: Qt Sql workspace store and project lock | core, Qt Core and Qt Sql |
| workspace command line | `mg_ws_cli`, `midigenesis_ws`, `midigenesis_ws_mcp` | core, storage, `mg_mcp`, `mg_studio_cli`; no Qt Widgets or Gui. `midigenesis_ws` also links the service (and with it Qt Network) for its calls to a model; `midigenesis_ws_mcp` does not |
| studio | `mg_gui`, `midigenesis_studio` | core, service, `mg_mcp`, `mg_studio_cli`, storage |
| command line | `midigenesis` | core only |
| studio command family | `mg_studio_cli`, `midigenesis_studio_core`: Qt-free studio commands | core and `mg_mcp`; no Qt, service, studio, storage or workspace command line |
| visualiser host | `midigenesis_visualhost`: optional projectM host | service and Qt Gui; no studio, tool service, storage or Qt Widgets |

The core never links Qt or network code. The `windows-msvc-core` preset builds and tests the core and the command
line with Qt absent from the CMake cache (see the [build guide](../guides/build.md)).

## The one authority: the workspace service

A song in a workspace project has exactly one authority, the workspace service. Every change (a manual note edit,
a lock change, an MGL compile, undo, redo, restore, an agent patch, a merge, an approval) is one call to its
compare-and-commit path:

- A change request names the revision it was prepared against. Inside the single write transaction the branch head is
  read again; a different revision is refused as stale and nothing is written. The service never merges silently.
- Locks are checked before every change. Only a person may change locks; an agent may never commit to the main branch
  or approve.
- The host binds the caller (person or agent); a caller named inside a request payload is ignored.
- The service reaches storage only through a store port: readers get a consistent snapshot, writers get the single
  write transaction. A Qt-free in-memory store serves the core tests; the SQLite adapter in `mg_workspace_qt` is the
  production one.
- One writer thread per workspace owns the database connection and runs every change in submission order. A full
  queue refuses at once; a stale commit is returned to the caller, never retried or rebased.
- Readers (piano roll, timeline, library index) receive an immutable snapshot of one committed version. A render
  started from an older version is discarded as stale.
- Network and generation work happen outside database transactions; results are committed before they are shown.

Two rules keep any competing authority out: only the service and the storage implementations call the store's write
operations, and only the storage adapter, the studio document and the workspace command line open workspace
databases or project locks. A new front end calls the service, directly or through the shared workspace command
contract (one JSON request and response format used by the workspace command line, the studio and the assistant
tool server). The older `midigenesis` command line with `.mgproj` files and the in-memory MCP sessions of the stdio
tool server do not write workspace songs.

## How the rules are enforced

- **Dependency rules.** [dependency-rules.json](dependency-rules.json) lists every rule with its ADR. There are
  three kinds: include rules (for example `core-no-qt`, `core-no-network`, `cli-core-only`), link rules (for example
  `core-links-no-qt`, `cli-links-core-only`) and construct rules (for example `provider-adapter-factory-only`,
  `network-objects-transport-only`, `workspace-writes-service-only`). The architecture check
  (`mg_repo_check architecture`, CTest `governance.architecture`) enforces them in every preset.
- **Configure-time link checks.** Configure fails if `mg_core` links Qt, AI or audio code, if the CLI links more
  than `mg_core`, or if `mg_mcp` links more than `mg_core`.
- **Qt-free source check.** `governance.qt_free_core` (`mg_repo_check qt-free-core`) refuses Qt headers anywhere in
  the core layer.
- **Qt-free build.** The `windows-msvc-core` preset builds and tests the core and the CLI with Qt disabled.

The checker reads source text. It follows includes through helper files outside the checked layer and links through
helper targets, conditional links and alias names (CTest `governance.architecture_indirect`); the message names each
step. An approved include exception stays approved: what its header brings in is printed as a `NOTE` line. Links set
as target properties are covered by the configure-time checks only.

## Design records

The decisions behind these rules are in [the architecture decisions](#reference-architecture-layers-portability-and-decisions):

- [0001](#adr-0001-the-composition-core-is-qt-free-and-network-free): the core is Qt-free and network-free.
- [0002](#adr-0002-mgl-lives-in-the-core): MGL lives in the core.
- [0003](#adr-0003-orchestration-state-and-role-contracts-live-in-the-core): orchestration state lives in the core; providers are reached through an interface.
- [0004](#adr-0004-provider-transport-lives-in-the-qt-service-layer): provider transport lives in the Qt service layer.
- [0005](#adr-0005-the-mcp-tool-service-is-a-separate-process-without-gui): the MCP tool service is a separate headless process.
- [0006](#adr-0006-the-cli-depends-on-the-core-only-the-studio-composes-all-layers): the CLI uses the core only; the studio composes all layers.
- [0007](#adr-0007-one-provider-factory-for-every-outbound-model-request): one provider factory builds every outbound model request.
- [0008](#adr-0008-one-authority-for-song-versions-and-checked-workspace-boundaries): one authority for song versions; storage and workspace command-line layers.

## More detail

- [Architecture boundaries](#architecture-boundaries-mg-009) (full copy).
- [Developer architecture guide](#reference-developer-architecture-guide-mg-577) (full copy: command layers,
  state graphs, piano-roll render backends, extension contracts and the full rule table).
- [Contributing](../../CONTRIBUTING.md) and the [build guide](../guides/build.md).

## Reference: Architecture: layers, portability and decisions

First the layers and the portability audit, then the eight decisions behind the rules in `docs/architecture/dependency-rules.json`. `mg_repo_check architecture` reads
the decisions: each one starts with
the comment line `decision: <name>`, and the rule file cites that name. Every decision
needs the parts Status, Context, Decision, Consequences and Rules, and lists the ids of its rules.

### Architecture boundaries (MG-009)

Checked against the code 2026-12-04. The diagram below is the original MG-009 picture; the MG-143 layer table and the
ADR list below are kept current, and the machine-readable layer contract is [dependency-rules.json](dependency-rules.json).

For the Studio 2.0 picture (workspace service, command layers, state graphs, render backends, extension contracts and
every dependency rule with its ADR), see the [developer architecture guide](#reference-developer-architecture-guide-mg-577).

```
                +-------------------+      +----------------------+
  prompt/config |  midigenesis CLI  |      |  midigenesis_studio  |  Qt Widgets
                +---------+---------+      +----------+-----------+
                          |                           |
                          |                 +---------v-----------+
                          |                 |  mg_gui (widgets)   |
                          |                 +---------+-----------+
                          |                 +---------v-----------+
                          |                 | mg_qtsupport        |  Qt Core/Network/Sql/Multimedia:
                          |                 | (LLM client, library|  optional local LLM, SQLite library,
                          |                 |  DB, playback, jobs)|  audio device playback, job runner
                          |                 +---------+-----------+
                          v                           v
          +--------------------------------------------------------------+
          | mg_core (pure C++20, STL only — NO Qt, NO AI runtime, NO audio) |
          | core: time, score, json, random, validate, project            |
          | midi: SMF read/write/import                                    |
          | theory, generators, analysis, evolution, export (WAV/MusicXML) |
          +--------------------------------------------------------------+
  optional isolated workers (models, experimental generators) talk to mg_qtsupport over a
  versioned protocol (MG-068/MG-096); they are separate processes and never linked into mg_core.
```

Allowed dependency directions: `cli → core`, `gui → qtsupport → core`, tests → anything.
Forbidden: `core → Qt/AI/audio`, `cli → Qt`, `core → gui`.

Enforcement:
1. `src/CMakeLists.txt` fails configure if `mg_core` links Qt/AI/audio or the CLI links more than `mg_core`.
2. `policy.repo_hygiene` (tests/cmake/repo_hygiene_test.cmake) fails if a source in core, midi, theory, generators, ai,
   analysis, evolution or export includes a Qt header; `governance.qt_free_core` (`mg_repo_check qt-free-core`) and
   `governance.architecture` cover the whole core layer.
3. The `windows-msvc-core` preset builds and tests core + CLI with Qt disabled (no Qt in the CMake cache).

#### Layers (MG-143)

MG-143 adds the Music Genesis Language, composer orchestration, provider transport and an MCP tool
service. The layer contract is machine-readable in [dependency-rules.json](dependency-rules.json) and
enforced by `mg_repo_check architecture` (CTest `governance.architecture`, every preset).

| Layer | Contents | May depend on |
|---|---|---|
| core (`mg_core`) | core, midi, theory, generators, ai, analysis, evolution, export, **mgl**, **orchestration state**; since Studio 2.0 also workspace, pianoroll, timeline, arrange, shell and composer (`MG_CORE_MODULES` in src/CMakeLists.txt) | the standard library and `mg_platform` (`src/platform`, the code for one operating system); no Qt, no network headers |
| service (`mg_qtsupport`) | provider transport, credentials, network policy (MG-139), workers, playback, library, extensions | core |
| tool service (`mg_mcp`, `midigenesis_mcp`) | MCP stdio server, no listening socket by default | core only (configure fails if `mg_mcp` links more than `mg_core`); never the service, the studio or Qt |
| storage (`mg_workspace_qt`) | Qt Sql workspace store and project lock (ADR 0008) | core, Qt Core and Qt Sql |
| workspace CLI (`mg_ws_cli`, `midigenesis_ws`, `midigenesis_ws_mcp`) | workspace command line and workspace MCP server (ADR 0008) | core, storage, `mg_mcp`, `mg_studio_cli`; no Qt Widgets or Gui. `midigenesis_ws` also links the service (and with it Qt Network) for its calls to a model; `midigenesis_ws_mcp` does not |
| studio (`mg_gui`, `midigenesis_studio`) | Qt Widgets application | core, service, `mg_mcp`, `mg_studio_cli`, storage |
| CLI (`midigenesis`) | headless command line | core only |
| studio command family (`mg_studio_cli`, `midigenesis_studio_core`, MG-662) | Qt-free studio commands (src/cli/studio_*.cpp) | core and `mg_mcp`; no Qt, service, studio, storage or workspace CLI |
| visualiser host (`midigenesis_visualhost`) | optional projectM host (src/visualhost) | service and Qt Gui; no studio, tool service, storage or Qt Widgets |

Decisions and their rules:

- [ADR 0001](#adr-0001-the-composition-core-is-qt-free-and-network-free): the core is Qt-free and network-free.
- [ADR 0002](#adr-0002-mgl-lives-in-the-core): MGL lives in the core.
- [ADR 0003](#adr-0003-orchestration-state-and-role-contracts-live-in-the-core): orchestration state lives in the core; providers are reached through an interface.
- [ADR 0004](#adr-0004-provider-transport-lives-in-the-qt-service-layer): provider transport lives in the Qt service layer.
- [ADR 0005](#adr-0005-the-mcp-tool-service-is-a-separate-process-without-gui): the MCP tool service is a separate headless process.
- [ADR 0006](#adr-0006-the-cli-depends-on-the-core-only-the-studio-composes-all-layers): the CLI uses the core only; the studio composes all layers.
- [ADR 0007](#adr-0007-one-provider-factory-for-every-outbound-model-request): one provider factory builds every outbound model request.
- [ADR 0008](#adr-0008-one-authority-for-song-versions-and-checked-workspace-boundaries): one authority for song versions; storage and workspace CLI layers.

### Portability audit (MG-132)

Audit snapshot of 2026-11-29 (MG-132); spot-checked against the code 2026-12-04: line numbers and the core
findings below were corrected, the rest was not re-audited.

**Read this section as history.** It describes 29 November 2026. Since 7 December 2026 MidiGenesis is also built and tested on
Linux x64 (GCC and Clang) and macOS arm64, as development platforms. Windows x64 stays the platform for releases.

**Release target: native Windows x64, MSVC, CMake presets, Qt 6 `msvc20xx_64`. At the time of the audit this was the only
platform that was built and tested.** Nothing in this document was compiled, linked or run on macOS,
Linux, iOS or iPadOS; no WSL, MinGW, Clang-on-Linux or cross toolchain was used or substituted for the
Windows build. Statements about other platforms are the result of reading the source, not of a build.

Audit date: 2026-11-29, by grep over `src/`, `include/`, `plugins/`, `tests/`, `cmake/`, the top-level
`CMakeLists.txt` and `CMakePresets.json`. Search terms: `windows.h`, `_WIN32`, `_MSC_VER`, `WIN32`,
`psapi`, `userenv`, `sddl`, `AppContainer`, `JobObject`, `CreateProcess`, `HANDLE`, `wchar_t`/`wstring`,
`#pragma comment`, `__declspec`, `.exe`, `QProcess`, `QStandardPaths`, `QSettings`, `Q_OS_`, `OpenGL`.

#### Findings in the code

| Location | What is Windows-specific | Guarded? |
|---|---|---|
| `src/qt/sandbox.cpp` (MG-096) | Entire isolation backend: `windows.h`, `sddl.h`, `userenv.h`, `#pragma comment(lib, "userenv.lib"/"advapi32.lib")`, AppContainer profile (`CreateAppContainerProfile`, `GetAppContainerFolderPath`), Job Object limits (`CreateJobObjectW`, `SetInformationJobObject`, `TerminateJobObject`), `CreateProcessW` with `PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES`, staged `run/w<pid>_<n>.exe` name | Yes: `#ifdef _WIN32`; the `#else` branch returns `sandbox.unavailable` ("isolation unavailable on this platform; refusing to run") — fail-closed, never runs unsandboxed |
| `include/midigenesis/qt/sandbox.h` | Comments describe the AppContainer design; API itself is Qt types only | n/a (portable API) |
| `src/export/package.cpp` (build facts) | `_MSC_FULL_VER` recorded in the reproducibility manifest | Yes: `#ifdef _MSC_VER`; other compilers simply omit the field |
| `src/export/package.cpp` (`safeFileName`) | File-name sanitiser replaces Windows-reserved characters (`<>:"/\|?*`) | Portable (conservative on every operating system) |
| `include/midigenesis/core/fs.h` | UTF-8 ↔ `std::filesystem::path` via `char8_t` (`u8string`) — avoids the Windows legacy code page | Portable C++20; on Linux and macOS it is a plain byte copy |
| `src/platform` (library `mg_platform`, added after the audit) | `windows.h`, for example for the CPU time of a campaign and for starting and stopping programs | Yes: one source file for each system; CMake picks the right one |
| `src/cli/studio/studio_core_host_main.cpp` (MG-662, after the audit) | `wmain`, `_setmode` binary stdio (`io.h`, `fcntl.h`) | Yes: `#ifdef _WIN32` |
| `src/gui/CMakeLists.txt` | `qt_add_executable(midigenesis_studio WIN32 ...)` (GUI subsystem) | Ignored by CMake on non-Windows; for macOS the install step writes the app bundle and its Info.plist (after the audit) |
| `src/qt/worker.cpp`, `src/qt/extensions.cpp` | Out-of-process workers/extensions via `QProcess` | Portable on desktop Qt; **`QProcess` is unavailable on iOS/iPadOS** |
| `plugins/sample_extension/extension.json` | `"executable": "sample_extension.exe"` | Data, not code: per-platform manifests needed |
| `src/gui/mainwindow.cpp` | `QStandardPaths::AppLocalDataLocation`, `QSettings` | Portable Qt APIs (map to `~/Library/...`, `~/.local/share/...`, app sandbox container). Since the audit the file also has small Windows parts of its own, behind `#ifdef _WIN32` |
| `src/qt/credentials.cpp`, `src/qt/transcript_cipher.cpp` (added after the audit) | Windows Credential Manager for the API key; the encryption service of Windows for transcripts | Yes: `#ifdef _WIN32` |
| `tests/tools/adversarial_worker.cpp` | `winsock2.h`, `windows.h`, `CreateProcessA`, `#pragma comment(lib, "ws2_32.lib")` — attack payload for the sandbox tests | Yes, since the audit: it is built on Windows only, and `test_sandbox` runs on Windows only |
| `tests/qt/test_sandbox.cpp`, `test_worker_host.cpp`, `test_extensions.cpp` | `.exe` names, `Z:/` drive paths | Test data; expectations are Windows-only |
| `tests/CMakeLists.txt` | Test `ENVIRONMENT` prepends Qt to `PATH` with an escaped `;` separator | Windows DLL search; Linux and macOS would use rpath / `LD_LIBRARY_PATH` / `DYLD_*` |
| `cmake/MidiGenesisCompilerFlags.cmake` | MSVC branch: `/W4 /permissive- /utf-8 /Zc:__cplusplus /Zc:preprocessor /EHsc /bigobj /Brepro /wd4251`, `/WX`, defines `NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS`, `/Brepro` link and librarian options | Yes: `if(MSVC)`; an `else()` branch sets `-Wall -Wextra -Wpedantic -ffp-contract=off [-Werror]` and is used by the Linux and macOS builds. The folder names of the build are left out of the programs only with `MIDIGENESIS_REPRODUCIBLE_PATHS=ON` (off by default) |
| `cmake/MidiGenesisAbiCheck.cmake` | Refuses MinGW and 32-bit kits, warns on non-`msvc20xx_64` prefixes | Applied to whatever Qt prefix is found; a macOS/Linux Qt kit would produce a "not a standard msvc20xx_64 kit" **warning**, not a failure |
| `cmake/MidiGenesisQt.cmake` | Default kit discovery globs `%SystemDrive%/Qt/6.*/msvc20*_64` | Inside `if(WIN32)`; other platforms rely on `CMAKE_PREFIX_PATH`/`QTDIR` |
| `CMakeLists.txt` | Warns when `NOT WIN32 OR NOT MSVC` ("unsupported portability experiments"); fatal only for 32-bit MSVC | Does not block other toolchains |
| `CMakePresets.json` | At the audit all presets were for Windows: Visual Studio 18 2026 / 17 2022 generators, `architecture: x64`, `condition: hostSystemName == Windows` | Since then there are also presets for Linux (GCC and Clang) and macOS (AppleClang), each with its own condition |
| `cmake/MidiGenesisInstall.cmake` | `InstallRequiredSystemLibraries` (VC++ runtime), `qt_generate_deploy_app_script` (windeployqt), CPack `ZIP` named `-win64`, `bin/` layout with DLLs beside the exe | Since the audit there is one package for each system: a ZIP `-win64`, a compressed archive `-linux-x64` and a disk image `-macos-arm64` with an app bundle. Windows stays the platform for releases |
| `cmake/gate.cmake`, `cmake/agent_slot.cmake`, `cmake/build_token.cmake` | Gate runner (`cmake --workflow --preset gate`), warm build slots and build tokens | Portable CMake scripts (MG-841, MG-842, MG-869 removed the PowerShell runners); the ledger tool `mg_ledger` is portable C++; the release tools (`mg_repo_check check-package`, `sbom`, `cmake/check_package.cmake`, MG-856) are portable C++/CMake, though the package check looks for Windows DLL names |

At the 2026-11-29 audit no Windows API, `windows.h`, `_WIN32` guard, `wchar_t` API, `psapi` or `#pragma comment`
appeared in `mg_core` (`src/core`, `midi`, `theory`, `generators`, `analysis`, `evolution`, `export`, `ai`) or in the
CLI. Since then the code for one system lies in `src/platform` (see the table above), and a few files of the core and of the
CLI have small parts behind `#ifdef _WIN32`; `windows.h` is used in the CLI and in `src/platform`, not in the core.
The core links no Qt (MG-009, proven by the `windows-msvc-core` preset).

#### Component table

| Component | Portable? | Windows-specific parts | What a macOS / Linux / iOS-iPadOS port would need |
|---|---|---|---|
| `mg_core` (core, midi, theory, generators, analysis, evolution, export, ai) | Yes by inspection (standard C++20 and its standard library, `std::filesystem`, UTF-8 paths via `fs.h`) | Only the guarded `_MSC_FULL_VER` field | Compile with Clang/GCC (libc++ / libstdc++ with full C++20 `<filesystem>`, `char8_t`); fix any new warnings under `-Wall -Wextra -Wpedantic -Werror`; confirm byte-identical outputs (deterministic RNG (random number generator) and SMF writer do not depend on `long` size or locale — must be re-proven by the golden tests on each platform) |
| `midigenesis` CLI | Yes by inspection | none | Same as core. Usable on iOS only as an embedded library, not a CLI |
| `mg_qtsupport` LLM client, SQLite library, playback, worker host, extensions | Desktop: yes (Qt Network/Sql/Multimedia/Concurrent); iOS: partial | none, except it hosts the sandbox | macOS/Linux: works with the platform Qt kit. iOS/iPadOS: no `QProcess`, so workers and extensions must become in-process (or be dropped); loopback LLM endpoint subject to App Transport Security exceptions for `http://127.0.0.1`; audio via Qt Multimedia's AVFoundation backend |
| `mg_qtsupport` sandbox (MG-096) | **No** (Windows-only backend; fail-closed elsewhere) | AppContainer, Job Objects, `CreateProcessW`, userenv/advapi32 | macOS: `sandbox-exec`/App Sandbox entitlements or a separate signed helper with `com.apple.security.app-sandbox` and no network entitlement, plus `setrlimit`. Linux: user namespaces + seccomp-bpf + cgroups v2 (e.g. bubblewrap-style) with no network namespace. iOS/iPadOS: no subprocesses — untrusted generators cannot be supported; keep the feature disabled |
| `mg_gui` / `midigenesis_studio` (Qt Widgets) | Desktop: yes; iOS: not suitable | `WIN32` executable flag | macOS: the app bundle, its Info.plist and macdeployqt are in place; an icon and a signature with a developer account are open. Linux: desktop file, icon, AppImage/Flatpak or distro packaging. iOS/iPadOS: Qt Widgets is not a touch-first UI; a Qt Quick front end over `mg_core` would be needed |
| Sample extension | Code yes (stdio JSON lines) | manifest names `sample_extension.exe` | Per-platform manifest (`executable` without `.exe`), executable bit, and codesigning on macOS; not possible on iOS |
| Build system (CMake, presets, flags, ABI check) | CMake logic mostly guarded | Visual Studio generators, x64 architecture, MSVC flags, `msvc20xx_64` ABI policy, Windows Qt discovery | Presets for Linux and macOS exist since the audit. Open: Xcode generator + Qt for iOS toolchain, an ABI policy for `macos`/`gcc_64`/`ios` Qt kits instead of the current warning |
| Tests | Core and most QtTest suites yes by inspection | `adversarial_worker.cpp` (built on Windows only), sandbox/worker/extension tests using `.exe` and `Z:/` paths, PATH-based Qt lookup | Done since the audit: the adversarial worker and the sandbox test are for Windows only, and the tests run on Linux and macOS in CI. Open: sandbox backends for other systems |
| Packaging (install, CPack, `cmake/check_package.cmake`) | Partly: a package is built for each system | VC++ runtime install, windeployqt layout, `-win64` ZIP, DLL checks | macOS: the disk image with the `.app` exists, notarisation is open; Linux: the compressed archive exists, AppImage/Flatpak/deb are open; iOS: Xcode archive and App Store/TestFlight. Each needs its own SBOM run and license review (MG-133) — e.g. Qt for iOS is statically linked, which changes the LGPL relinking obligation substantially |
| Governance tooling (`mg_repo_check`, `mg_ledger`, `cmake -P` scripts) | Yes (standard C++20 and CMake; `governance.r6_tooling_portable`, `governance.r6_no_python_tooling`) | `mg_repo_check`'s offline probe observer has one part for Windows and one for Linux and macOS | Build with the platform's C++20 compiler |

#### Constraints kept by the current code (do not regress)

- `mg_core` must stay free of Qt and of `windows.h`. Code for one system belongs in `src/platform`; the few small parts left
  in the core stay behind `#ifdef _WIN32` with a portable `#else` branch.
- Paths cross the core boundary as UTF-8 `std::string` and are converted only through `core/fs.h`.
- Platform-specific services live in `mg_qtsupport` behind portable interfaces; unsupported platforms must
  fail closed (as the sandbox does), never silently degrade security.
- No WSL/MinGW/Cygwin build may stand in for the Windows release build; MinGW kits are refused at configure.

#### Status

Portability audit only. Windows x64 MSVC remains the sole release target. When the audit was written no other platform had
been built or tested; for Linux and macOS this has changed (see the start of this section). A release for another platform
is future work and requires its own feature specification, build evidence and license review.

<!-- decision: 0001-qt-free-network-free-core -->
### ADR 0001: The composition core is Qt-free and network-free

Note (2026-12-04): since Studio 2.0 `mg_core` also builds workspace, pianoroll, timeline, arrange, shell and composer (`MG_CORE_MODULES` in src/CMakeLists.txt); ADR 0008 extends the core layer to them.

#### Status
Accepted (2026-11-30, MG-143)

#### Context
The constitution requires an offline, deterministic core that builds without Qt, GPUs, models or a network. Later work adds language-model providers, which tempts direct network code in composition logic.

#### Decision
`mg_core` (core, midi, theory, generators, ai, analysis, evolution, export, mgl, orchestration) includes no Qt headers, no operating-system network headers and links no Qt library, directly or transitively. Network access exists only in the Qt service layer behind the MG-139 policy.

#### Consequences
The core builds in the `windows-msvc-core` preset and can be reused headless (CLI, tool service). Provider calls from core logic go through an interface implemented outside the core (ADR 0003).

#### Rules
- core-no-qt
- core-no-network
- core-links-no-qt

<!-- decision: 0002-mgl-in-core -->
### ADR 0002: MGL lives in the core

#### Status
Accepted (2026-11-30, MG-143)

#### Context
The Music Genesis Language (MG-147..166) parses, validates and compiles to the canonical Composition. It must run in the CLI, the tool service and the studio, and in tests without Qt.

#### Decision
MGL is part of `mg_core` (`src/mgl`, `include/midigenesis/mgl`). It may use core modules (score, time, theory, generators registry) and must not include service, studio or tool-service headers.

#### Consequences
One deterministic compiler for every front end; MGL never performs I/O beyond what callers pass in.

#### Rules
- core-no-outer-layers

<!-- decision: 0003-orchestration-state-in-core -->
### ADR 0003: Orchestration state and role contracts live in the core

#### Status
Accepted (2026-11-30, MG-143)

#### Context
Composer orchestration (MG-202..221) holds composition state, role contracts, proposals and revision logic, and needs a language model for some roles.

#### Decision
State, role contracts, typed proposals and conflict resolution are Qt-free core code. Model calls happen only through an abstract provider interface declared in the core and implemented in the service layer (MG-167); core code must not include transport headers.

#### Consequences
Orchestration is testable with deterministic mock providers in the core preset; real providers are injected by the studio, CLI or tool service.

#### Rules
- orchestration-no-transport

<!-- decision: 0004-provider-transport-in-service-layer -->
### ADR 0004: Provider transport lives in the Qt service layer

Note (2026-12-04): the optional visualiser host `midigenesis_visualhost` (src/visualhost, MG-296) is a service-layer process: it links `mg_qtsupport` and Qt Gui (OpenGL context only), never the studio, Qt Widgets, the tool service or the storage adapter.

#### Status
Accepted (2026-11-30, MG-143)

#### Context
Claude Messages API, local OpenAI-compatible endpoints, credentials and the networking policy need Qt Network, TLS and settings storage.

#### Decision
`mg_qtsupport` owns provider transport, credentials, network policy, workers, playback and the library. It may depend on the core, never on the studio (no widgets) or the tool service.

#### Consequences
The same transport serves the studio and the tool service; GUI concerns stay in the studio.

#### Rules
- service-no-studio
- service-links-no-studio
- visualhost-no-studio
- visualhost-links-no-studio

<!-- decision: 0005-mcp-tool-service-process -->
### ADR 0005: The MCP tool service is a separate process without GUI

Note (2026-12-04): `midigenesis_mcp` links only `mg_mcp`, which links only `mg_core` (configure-time check in src/CMakeLists.txt); it does not use the service layer. The workspace MCP server `midigenesis_ws_mcp` belongs to the wscli layer (ADR 0008).

#### Status
Accepted (2026-11-30, MG-143)

#### Context
Claude Desktop/Code connect to MidiGenesis tools over MCP stdio (MG-182..201). A GUI dependency would make the server heavy and risky; a listening socket would widen the attack surface.

#### Decision
`midigenesis_mcp` is a separate executable linking the core and, where needed, the service layer; it never links the studio or Qt Widgets/Gui and opens no listening socket by default.

#### Consequences
The tool service runs headless and can be sandboxed; GUI-only features are not exposed as tools.

#### Rules
- toolservice-no-studio
- toolservice-links-no-studio

<!-- decision: 0006-cli-and-studio-composition -->
### ADR 0006: The CLI depends on the core only; the studio composes all layers

Note (2026-12-04): the studio (`mg_gui`) now links `mg_qtsupport`, `mg_mcp`, `mg_workspace_qt` and, for the album commands, `mg_studio_cli`; the Qt-free studio command family (`mg_studio_cli`, host `midigenesis_studio_core`, MG-662) links only `mg_core` and `mg_mcp`.

#### Status
Accepted (2026-11-30, MG-143)

#### Context
The CLI must work in headless and Qt-free builds; the studio integrates every capability.

#### Decision
The `midigenesis` CLI links and includes only the core. The studio (`mg_gui`, `midigenesis_studio`) may depend on the core, the service layer and Qt Widgets.

#### Consequences
Every CLI feature is available in the Qt-free core build; provider features in the CLI, if ever added, require a new ADR.

#### Rules
- cli-core-only
- cli-links-core-only
- studio-cli-links-core-mcp-only

<!-- decision: 0007-unified-provider-factory -->
### ADR 0007: One provider factory for every outbound model request

#### Status
Accepted (2026-11-30, MG-482)

#### Context
Before MG-482, each studio feature assembled its own provider chain (compose with Claude, compose with a local
server, the composer session, the provider studio check, the Models connection test, and the developer smoke and
hybrid-run tools). Some chains lacked the privacy filter, the budget or the audit. A new feature could construct an
adapter directly and skip any of them (server-side request forgery guidance: one choke point, S401; failover policy: S400).

#### Decision
`mg::qt::ProviderFactory` (src/qt/provider_factory.cpp) is the only production code that constructs
`ClaudeMessagesProvider`, `OpenAiCompatibleProvider` and `ClaudeCodeCliProvider`. Every chain is, outermost first: validation -> audit ->
privacy -> budget -> consent gate (when a store is given) -> account failover (Claude, 401/403 only) -> optional inner
guard -> adapter. The adapter's guarded transport (src/qt/llm.cpp) is the only code that creates Qt network objects
(S402). `ClaudeCodeCliProvider` creates none: it starts the `claude` program, which makes its own connections. A provider that requires consent is refused unless a gate or an embedded consent check is present. Loopback
local endpoints need none (MG-171).

#### Consequences
New entry points obtain chains from the window's factory, and tests install mock adapters through
`setAdapterBuilder`. Adapter contract tests under tests/qt and tests/gui may still construct adapters directly against
loopback fake servers, because testing the adapter itself is their purpose. The rules cover src/, include/ (network
objects) and the outbound developer tools in tests/tools.

MG-486 amendment (2026-11-30): consent grants (`ConsentStore::grant`) are written only where the user answered the
consent prompt (the consent dialog, the main window, the composer session and the provider studio) and by the explicitly
invoked owner smoke tool. Provider, orchestration, resume and recovery code can never grant or restore consent, so
reopening a project or resuming a task never re-authorizes network use. Whether consent is required is decided by the
single Qt-free rule `mg::ai::consentRequired` (loopback exempt by default, gated under the explicit "require" policy).

MG-587 amendment (2026-12-01): the one-step Claude connect (`src/qt/claude_connect_service.cpp`, called only from the
"Connect Claude" dialog after the person pressed Connect with the consent statement shown) records that answer as a
persistent grant for the official destination and the selected model; it is rolled back when the connect fails.

AI-first integration amendment (2026-12-02): the studio's AI connection route (`src/gui/ai_connection.cpp`) asks the
person with the MG-171 consent dialog (or the window's consent prompter) when the configured provider needs consent that
is not recorded, and writes the grant only from that answer, on the window's thread, in the person's AI request.

MG-5240 amendment (2026-12-27): what is booked when a request gives no complete usage is decided in one place,
`keyRingCostWithoutUsage` (`src/ai/keys/key_ring.cpp`), for the window's limits, the limit of the AI verbs, the limit of a
key, the request's cost record and batches. Three things cost nothing: a refusal on a closed list of statuses, a request that the
program itself stops before sending, and a failed request of a batch at Claude's own address. Every other ending keeps the worst
case, a status that nobody knows included, and so does an error that names tokens. A song's own cost record keeps the worst case
after every request that left. The table is in
[cost-decision.md](../../specs/5240-mg-5240-limits-count-enough/contracts/cost-decision.md). The worst case is an estimate, so no
limit is exact. `estimateInputTokensUpperBound` counts an answer that goes back with its thinking as the service counted it.

MG-654 amendment (owner decision 2026-12-04): `src/cli_ws/mcp_main.cpp` is on the allow list of
consent-grant-user-sites-only. It is not a provider consent site: it grants only the MCP `project.mutate` capability, and
only from the person's own `midigenesis_ws_mcp --grant-merge BRANCH` launch flag, so that `song.merge` and `song.promote`
can merge into that branch as the person. Without the flag nothing is granted.

MG-4036 amendment (lead decision 2026-12-23): `src/gui/context_action_dialog.cpp` and `src/cli/studio/studio_critique.cpp`
may each hold exactly one `ai::sendrights::rightsBook().grant(...)` (`allow_one` of consent-grant-user-sites-only), which
records the person's right to send an imported song after their Yes in the question or their `--send-rights-confirmed`. It is
not a provider consent, and a second or any other grant in one of these files makes the check fail.

#### Rules
- provider-adapter-factory-only
- network-objects-transport-only
- consent-grant-user-sites-only

<!-- decision: 0008-workspace-single-authority -->
### ADR 0008: One authority for song versions and checked workspace boundaries

#### Status
Accepted (2026-11-30, MG-336)

#### Context
Studio 2.0 moved the song into one workspace database owned by the workspace service (ADR R3-0001,
docs/lab/engineering/rounds/round3/adr/0001-workspace.md). The studio document, MGL editor, workbench, composer session, workspace command line,
legacy import and the assistant host (MCP) all change music, and each must do so through the service's single
compare-and-commit path; a second code path that writes versions would bring back the stale-overwrite class the
workspace removes. The new modules (workspace contracts, piano-roll and timeline models, the Qt Sql storage adapter
and the workspace command-line programs) were not yet covered by the MG-143 dependency rules. Architecture checks that
run in every gate are a form of fitness function: an automated, objective test of an architectural property (S596).

#### Decision
- The Qt-free core layer also covers src/workspace, src/pianoroll and src/timeline (and their headers), so the core
  rules of ADR 0001 and 0002 apply to them.
- Layer `storage` (src/workspace_qt, target mg_workspace_qt) may use Qt Core and Qt Sql only: no Widgets, Gui or
  Network includes or links, no studio, service or tool-server headers.
- Layer `wscli` (src/cli_ws; mg_ws_cli, midigenesis_ws, midigenesis_ws_mcp) may use the core, the storage adapter
  and the tool-server library only: no Widgets, Gui or Network, no studio or provider service. Amended 2026-12-12, see below.
- Only the workspace service and the storage implementations call the store's write operations (workspace, branch,
  head, revision and checkpoint records). Every other component submits changes through the service.
- Only the storage adapter, the studio document and the workspace command-line programs open workspace databases or
  project locks.
- Every edit path is listed in tools/repo_check/data/edit-paths.md and checked against the tree by
  `mg_repo_check edit-paths` (tools/repo_check/checks/edit_paths.cpp, CTest governance.edit_paths; ported from
  scripts/edit_paths_check.py by MG-836).

##### Amendment 2026-12-12 (MG-1196 T011, owner decision option A)
Owner, project manager session 2026-12-12 10:16 (US Eastern time), on the MG-1196 question (A: link the studio command line to the network, B: a
separate local host, C: a narrower scope): "Link studio to network".

`mg_ws_cli` and `midigenesis_ws` may link the service layer (`mg_qtsupport`), and one file, `src/cli_ws/studio_host.cpp`,
may include its provider factory and provider settings headers (rule `wscli-no-gui-network`, `allow_includes`), for one call: `studio critique s5a` to `local:qwen`. Consent is checked first, the network
mode is local-only (loopback), redirects are refused, and there is one request with no retry and no other provider.
Every other service header, and network, Widgets and Gui headers, stay forbidden in the whole layer, and `midigenesis_ws_mcp` still links no
network or service code.

#### Consequences
A new front end must call the service (directly or through the shared command contract) and is caught by the checks
otherwise; a new kind of change needs an inventory row. Tests and test tools may still construct stores directly to
exercise them. The rules cover production sources under src/ and include/.

#### Rules
- storage-no-gui-network
- wscli-no-gui-network
- storage-links-core-sql-only
- wscli-links-no-gui-network
- wscli-links-no-gui
- workspace-writes-service-only
- workspace-open-hosts-only

## Reference: Developer architecture guide (MG-577)

This guide is for contributors. It explains how MidiGenesis is put together in Round 3: the one authority that changes
a song, the command layers, the state graphs, the piano-roll render backends and the contracts an extension can use.
It does not replace the decisions themselves: every rule here comes from an ADR (see "ADR index") and from the
machine-readable rule file `docs/architecture/dependency-rules.json`, which `mg_repo_check architecture` enforces
(CTest `governance.architecture`). The original layer picture is in [Architecture boundaries](#architecture-boundaries-mg-009).

### Layers

| Layer | Targets and folders | May use |
|---|---|---|
| core | `mg_core`: core, midi, theory, generators, analysis, evolution, export, ai (contracts), mgl, orchestration, workspace, pianoroll, timeline, shell models | the standard library and `mg_platform`: no Qt, no network headers |
| storage | `mg_workspace_qt` (`src/workspace_qt`) | core, Qt Core and Qt Sql only |
| service | `mg_qtsupport` (`src/qt`): provider transport, credentials, network policy, workers, playback | core |
| tool service | `midigenesis_mcp` and the MCP library (`src/mcp`) | core only; never the service, the studio or Qt |
| workspace command line | `mg_ws_cli`, `midigenesis_ws`, `midigenesis_ws_mcp` (`src/cli_ws`) | core, storage, tool-service library; no Widgets or Gui. `midigenesis_ws` also links the service (and with it Qt Network) for its calls to a model; `midigenesis_ws_mcp` does not |
| studio | `mg_gui`, `midigenesis_studio` (`src/gui`) | everything above |
| command line | `midigenesis` (`src/cli`) | core only |

The core never links Qt or network code. Two rules enforce it, `core-no-qt` (includes) and `core-links-no-qt` (links,
transitively), and the `windows-msvc-core` preset builds and tests the core and command line with Qt absent from the
CMake cache (ADR 0001).

### The one authority: the workspace service

A song in a workspace project has exactly one authority: `WorkspaceService` (ADR R3-0001, ADR 0008). Every change -
manual note edit, lock change, MGL compile, undo, redo, restore, agent patch, merge, approval - is one call to its
compare-and-commit path:

- A change request names the revision token it was prepared against. Inside the single write transaction the branch
  head is read again; a different token is refused as stale (`ws.service.stale`) and the commit writes no record. The service
  never merges silently.
- Locks are checked before every mutation (`lockViolations`, the same check the coordinator uses). Only a person may
  change locks; an agent may never commit to the main branch or approve.
- The caller (actor) is bound by the host, never read from a request payload.
- The service talks to storage only through the store port: a `StoreReader` is a consistent snapshot, a
  `StoreTransaction` is the single write transaction. `MemoryWorkspaceStore` is the Qt-free reference
  implementation used by core tests; the SQLite adapter in `mg_workspace_qt` is the production one.
- **Writer queue.** One writer thread per workspace owns the database connection. Every mutation is a job run there in
  submission order; submitting never waits, and a full queue refuses at once (`ws.queue.full`). The queue never retries
  or rebases a stale commit; it returns it to the submitter. Readers open their own store on their own thread.
- **Read models.** Readers (piano roll, timeline, library index) receive an immutable published snapshot of one
  committed version. Publishing a newer one never changes a snapshot a reader holds; a render started from an older
  token is discarded as stale.
- Network and generation work happen outside database transactions; results are committed before they are shown as
  available.

**No competing authority.** Two construct rules keep it that way: `workspace-writes-service-only` (only the service and
the storage implementations call the store's write operations) and `workspace-open-hosts-only` (only the storage
adapter, the studio document and the workspace command line open workspace databases or project locks). One more file
is on the second rule's list: `src/gui/compose_record.cpp` opens only the `compose-calls` record, the count of paid
requests for songs without a song folder, and never a song. Its two functions that open the record or take a lock take no
path, only the record's own folder, so ADR 0008's single authority over songs stands (MG-5309, ruling 520). Every edit
path is listed in the [edit-path inventory](../../tools/repo_check/data/edit-paths.md) and checked against the tree by
`mg_repo_check edit-paths` (CTest `governance.edit_paths`). Legacy paths that do not write workspace songs remain:
the `midigenesis` command line with `.mgproj` files, the in-memory MCP sessions of the stdio tool server, and the older
in-memory composer session panel. A new front end calls the service, directly or through the shared command contract.

### Command bus

There are two command layers, one for songs and one for the studio's actions.

- **Shared workspace command contract** (`include/midigenesis/workspace/commands.h`). One JSON request and response
  format for every front end over the same service: the workspace command line, the studio and the assistant tool
  server. Commands: `workspace.info`, `branch.list`, `branch.create`, `snapshot.read`, `change.stage`,
  `change.commit`, `revision.restore`, `history.list`, `checkpoint.create`, `checkpoint.latest`. The host binds the
  caller (`hostActor`): the command line and studio act for the person, the tool server as an agent, and payload fields
  such as "actor" are ignored. Unknown commands are refused (`ws.command.unknown`); service errors pass through.
- **Studio command dispatcher** (`include/midigenesis/shell/commands.h`). One registered command per identifier (the
  action object names, for example `actionUndo`), started the same way from a menu, shortcut, button, command search or
  script, with one refusal order: unknown, disabled, no song, read-only, stale. The handler's own commit path stays the
  authority for stale refusals during the commit.

### State graphs

| Graph | What it is | Persisted or derived |
|---|---|---|
| Revision graph | Immutable versions with ordered parent links (first parent = prepared on, further parents = merged) and one head per branch. `verifyRevisionGraph` reports structural and content-hash findings and never repairs. | Persisted (revisions, parents, branch heads); the graph view is derived per snapshot |
| Task DAG (directed acyclic graph) | A song session's plan: tasks with a kind, a region and a role; edges that would close a cycle are refused; a task is ready when its prerequisites succeeded. | Persisted by the session service (sessions, tasks, dependencies, events) |
| Session lifecycle | Task states move only by appending a transition event with the status projection; stale moves are refused; reopening applies the restart rule (running tasks become interrupted or uncertain) and sends nothing. | Persisted; loading replays events to the stored status |
| Coordinator staging state | `CompositionState`: the Qt-free staging and validation engine (stage, preview, lock invariant) used by the older composer session. | In memory; its approved result is committed by the service, not published by itself |

### Render backends

- **Draw list.** One scene, layer order, viewport and theme produce a deterministic, backend-neutral `DrawList`. Any
  `RenderBackend` executes it.
- **Raster backend.** `QPainterRollBackend` (`src/gui/pianoroll_raster.h`) is always available.
- **Accelerated backend.** `RollGlSurface` (`src/gui/pianoroll_accel.h`) presents the same draw list through
  OpenGL. `decideBackend` turns a preference (off by default) and a probe into a path and a stated reason; remote
  sessions, missing modules, old GL, software renderers (for "auto") and an earlier context loss keep the raster path.
  Hit testing and the accessible note list never depend on the path, and a context loss falls back without losing an
  edit in progress.
- **Render cache.** `buildDrawListCached` reuses the static grid prefix of a frame and returns exactly what
  `buildDrawList` returns.
- **Async jobs and thread roles.** `JobScheduler` (`include/midigenesis/core/jobs.h`) runs bounded worker threads with a
  bounded queue; a full queue refuses at once (`jobs.queue.full`) and cancellation is cooperative. The UI thread only
  paints and handles input: the network transport and song generation ask `onUiThread()` and refuse there.

### Extension contracts

- **MCP tool registry** (`include/midigenesis/mcp/tool_registry.h`). Every tool is a typed musical contract: name,
  version, bounded input and output schemas, capabilities from a closed set and one side-effect class. Names or
  capabilities that mention shell, process, file, network or credentials are refused.
- **Curated role tools** (`include/midigenesis/mcp/role_tools.h`). A role offered to Claude or a local model gets a
  strict projection of at most its curated read/analyze/propose tools; propose only stores a candidate on a draft branch.
- **Song-workspace tools** (`include/midigenesis/mcp/song_workspace.h`). A host that binds a workspace registers
  `song.info`, `song.read`, `song.history`, `song.export`, `song.propose` and `song.compose_draft`. There is no tool that approves, restores or changes
  locks; the person approves in the studio. `song.merge` and `song.promote` (MG-654) exist only when the person starts
  `midigenesis_ws_mcp --grant-merge BRANCH`: they merge only into that branch, as the person, with the studio's stale,
  lock and conflict checks. The start flag is the only consent: nobody is asked before each merge. The option is given once; a
  missing, archived or path-like branch, or a second `--grant-merge`, stops the launch with exit 2 before it serves.
- **Provider adapters.** Only the provider factory constructs the Claude, OpenAI-compatible and Claude Code adapters
  (`provider-adapter-factory-only`), only the guarded transport creates network objects
  (`network-objects-transport-only`), and consent is granted only at the user-facing sites
  (`consent-grant-user-sites-only`) (ADR 0007). A chain for a provider that needs consent but has no way to ask is
  refused (`factory.consent_missing`). A new adapter goes into the factory, behind the same layers.
- **Worker extensions.** Discovery only reads manifests; an extension process starts only after the person enables it.
  It then runs with the rights of your user account and can read your files. On Linux and macOS it starts without network
  access; on Windows the network is not blocked. The AppContainer sandbox (`runSandboxed`) exists and is tested, but no
  part of the studio or the command lines uses it yet.

### Dependency rules

Every rule of `docs/architecture/dependency-rules.json`, with the ADR that decides it.

| Rule | Kind | ADR | What it forbids |
|---|---|---|---|
| `core-no-qt` | include | ADR 0001 | Qt headers in the core |
| `core-no-network` | include | ADR 0001 | socket, HTTP and curl headers in the core |
| `core-no-outer-layers` | include | ADR 0002 | core including service, studio or tool-server headers |
| `orchestration-no-transport` | include | ADR 0003 | orchestration including the provider transport, network policy or provider headers |
| `service-no-studio` | include | ADR 0004 | the service layer including studio, tool-server or widget headers |
| `toolservice-no-studio` | include | ADR 0005 | the tool service including studio or widget headers |
| `cli-core-only` | include | ADR 0006 | the command line including Qt, service, studio or tool-server headers |
| `storage-no-gui-network` | include | ADR 0008 | the storage adapter including widget, GUI, network, service, studio or tool-server headers |
| `wscli-no-gui-network` | include | ADR 0008 | the workspace command line including widget, GUI, network or studio headers, or any service header; only `src/cli_ws/studio_host.cpp` may include the provider factory and provider settings |
| `visualhost-no-studio` | include | ADR 0004 | the visualiser host including studio, tool-server, storage or widget headers |
| `core-links-no-qt` | link | ADR 0001 | `mg_core` linking Qt, the service or the studio, transitively |
| `cli-links-core-only` | link | ADR 0006 | `midigenesis` linking Qt, the service or the studio |
| `toolservice-links-no-studio` | link | ADR 0005 | `midigenesis_mcp` linking the studio, Qt Widgets or Qt Gui |
| `service-links-no-studio` | link | ADR 0004 | `mg_qtsupport` linking the studio or Qt Widgets |
| `storage-links-core-sql-only` | link | ADR 0008 | `mg_workspace_qt` linking Qt Network, Widgets, Gui, the service or the studio |
| `wscli-links-no-gui-network` | link | ADR 0008 | the workspace MCP host linking Qt Network, Widgets, Gui, the service or the studio |
| `wscli-links-no-gui` | link | ADR 0008 | `mg_ws_cli` and `midigenesis_ws` linking Qt Widgets, Gui or the studio |
| `studio-cli-links-core-mcp-only` | link | ADR 0006 | `mg_studio_cli` and its Qt-free studio host (src/cli/studio_core_host_main.cpp) linking Qt, the service, the studio, the storage adapter or the workspace command line |
| `visualhost-links-no-studio` | link | ADR 0004 | `midigenesis_visualhost` linking the studio, the tool service, the storage adapter or Qt Widgets |
| `provider-adapter-factory-only` | construct | ADR 0007 | constructing provider adapters outside the factory |
| `network-objects-transport-only` | construct | ADR 0007 | creating network objects outside the guarded transport |
| `consent-grant-user-sites-only` | construct | ADR 0007 | granting consent outside the user-facing consent sites |
| `workspace-writes-service-only` | construct | ADR 0008 | calling store write operations outside the service and storage implementations |
| `workspace-open-hosts-only` | construct | ADR 0008 | opening workspace databases or project locks outside the allowed hosts |

### ADR index

| ADR | Decision |
|---|---|
| ADR 0001 | [Qt-free, network-free core](#adr-0001-the-composition-core-is-qt-free-and-network-free) |
| ADR 0002 | [MGL in the core](#adr-0002-mgl-lives-in-the-core) |
| ADR 0003 | [Orchestration state in the core](#adr-0003-orchestration-state-and-role-contracts-live-in-the-core) |
| ADR 0004 | [Provider transport in the service layer](#adr-0004-provider-transport-lives-in-the-qt-service-layer) |
| ADR 0005 | [MCP tool service as a separate process](#adr-0005-the-mcp-tool-service-is-a-separate-process-without-gui) |
| ADR 0006 | [Command line and studio composition](#adr-0006-the-cli-depends-on-the-core-only-the-studio-composes-all-layers) |
| ADR 0007 | [Unified provider factory](#adr-0007-one-provider-factory-for-every-outbound-model-request) |
| ADR 0008 | [Workspace single authority and checked boundaries](#adr-0008-one-authority-for-song-versions-and-checked-workspace-boundaries) |
| ADR R3-0001 | [One authoritative song workspace database with Qt-free contracts](../lab/engineering/rounds/round3/adr/0001-workspace.md) |

### Limitations

- The rule checker matches includes, link edges and construct patterns in source text; it does not prove the absence
  of every possible indirect dependency.
- ADR R3-0001 is marked "Proposed"; its decision is implemented and enforced through ADR 0008's rules.
- The workspace command line and tool-server targets still depend on Qt Core and Qt Sql through the storage adapter
  until a Qt-free SQLite adapter is approved (ADR R3-0001, alternative A).

### Related documents

- [Architecture boundaries](#architecture-boundaries-mg-009) and [edit-path inventory](../../tools/repo_check/data/edit-paths.md).
- [AI composer guide](../guides/ai-composer.md) and [privacy and security guide](../guides/privacy-security.md).
- [Build guide](../guides/build.md) and [workspace command line](../cli/README.md#reference-song-workspace-command-line).

### Source facts

Checked by `mg_repo_check guide-facts --guide developer-architecture` (CTest
`docs.guide_developer_architecture`).

| Claim | File | Symbol | Test | Code |
|---|---|---|---|---|
| The workspace service is the single authority | `include/midigenesis/workspace/service.h` | `class WorkspaceService` | `core.workspace_service_standalone` | - |
| Commit refuses a stale revision token | `include/midigenesis/workspace/service.h` | `Result<CommitResult> commit(const ChangeRequest& request, const Actor& caller);` | `core.workspace_service_standalone` | `ws.service.stale` |
| Stage validates without storing | `include/midigenesis/workspace/service.h` | `Result<StagedChange> stage(` | `core.workspace_service_standalone` | - |
| Locks are checked with the coordinator's invariant | `include/midigenesis/orchestration/state.h` | `lockViolations` | `core.region_locks` | - |
| Store port: snapshot readers and one write transaction | `include/midigenesis/workspace/store.h` | `class StoreTransaction : public StoreReader` | `core.workspace_atomic_standalone` | - |
| Qt-free reference store | `include/midigenesis/workspace/store.h` | `class MemoryWorkspaceStore` | `core.workspace_service_standalone` | - |
| One writer thread; a full queue refuses | `include/midigenesis/workspace/writer_queue.h` | `class WriterQueue` | `core.workspace_writer_standalone` | `ws.queue.full` |
| Writer queue on SQLite | `include/midigenesis/workspace/writer_queue.h` | `class WriterQueue` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::writerQueuePortOnSqlite` | - |
| Immutable published read models | `include/midigenesis/workspace/read_model.h` | `class ReadModelPublisher` | `core.workspace_read_model_standalone` | - |
| Stale renders are discarded | `include/midigenesis/workspace/read_model.h` | `struct RenderTicket` | `core.workspace_read_model_standalone` | - |
| Edit paths are inventoried and checked | `tools/repo_check/checks/edit_paths.cpp` | `edit-paths.md` | `governance.edit_paths` | - |
| Architecture rules are checked | `tools/repo_check/checks/architecture.cpp` | `dependency-rules.json` | `governance.architecture` | - |
| Python and PowerShell tooling stays in the allowed places | `tools/repo_check/checks/no_python_tooling.cpp` | `no-python-tooling` | `governance.r6_no_python_tooling` | - |
| The shared command contract | `include/midigenesis/workspace/commands.h` | `Json executeCommand(WorkspaceService& service, const Json& request, const Actor& caller);` | `core.workspace_service_standalone` | `ws.command.unknown` |
| The host binds the caller | `include/midigenesis/workspace/commands.h` | `Actor hostActor(Host h` | `core.mcp_song_workspace_standalone` | - |
| The workspace command line runs commands | `src/cli_ws/ws_cli.cpp` | `executeCommand` | `test_ws_cli` | - |
| The studio command dispatcher | `include/midigenesis/shell/commands.h` | `class CommandDispatcher` | `core.shell_presentation` | - |
| Revision graph verification | `include/midigenesis/workspace/revision_graph.h` | `verifyRevisionGraph` | `core.workspace_revision_graph_standalone` | - |
| Task DAG per song | `include/midigenesis/orchestration/task_dag.h` | `planSongDag` | `core.orchestration_tasks` | - |
| Sessions persist tasks and events | `include/midigenesis/orchestration/session_service.h` | `Orchestration sessions (MG-359)` | `test_session_sqlite` | - |
| Coordinator staging state | `include/midigenesis/orchestration/state.h` | `class CompositionState {` | `core.orchestration_standalone` | - |
| Backend-neutral draw list | `include/midigenesis/pianoroll/drawlist.h` | `class RenderBackend` | `core.pianoroll_layers` | - |
| Raster backend | `src/gui/pianoroll_raster.h` | `class QPainterRollBackend` | `tests/gui/test_layered_roll_accel.cpp::sameDrawingRoutineAndOutput` | - |
| Accelerated backend | `src/gui/pianoroll_accel.h` | `class RollGlSurface` | `tests/gui/test_layered_roll_accel.cpp::everyRefusalKeepsSoftware` | - |
| Backend selection keeps software when needed | `include/midigenesis/pianoroll/backend_select.h` | `decideBackend` | `core.pianoroll_backend` | - |
| Hits identical across paths and context loss | `include/midigenesis/pianoroll/backend_select.h` | `Hit testing never depends on the path` | `tests/gui/test_layered_roll_accel.cpp::hitsIdenticalAcrossPathsAndContextLoss` | - |
| Context loss keeps the edit | `include/midigenesis/pianoroll/backend_select.h` | `describeFallback` | `tests/gui/test_render_fallback.cpp::dragAcrossContextLossCommitsSameEdit` | - |
| Render cache returns the same draw list | `include/midigenesis/pianoroll/render_cache.h` | `buildDrawListCached` | `core.pianoroll_stress` | - |
| Bounded jobs; full queue refused | `include/midigenesis/core/jobs.h` | `class JobScheduler` | `core.jobs_standalone` | `jobs.queue.full` |
| Transport refuses on the UI thread | `include/midigenesis/core/jobs.h` | `bool onUiThread();` | `tests/gui/test_async_jobs.cpp::transportRefusesOnUiThread` | - |
| Tool registry refuses shell, file and network tools | `include/midigenesis/mcp/tool_registry.h` | `class ToolRegistry` | `tests/unit/test_mcp_registry.cpp::noShellFileOrNetworkTools` | - |
| Role tools: strict projection, propose stages only | `include/midigenesis/mcp/role_tools.h` | `buildRoleClientTools` | `tests/unit/test_mcp_role_tools.cpp::toolLoopStagesProposalOnly` | - |
| Song-workspace tools registered by a host | `include/midigenesis/mcp/song_workspace.h` | `registerSongWorkspaceTools` | `core.mcp_song_workspace_standalone` | - |
| Only the factory builds provider chains | `include/midigenesis/qt/provider_factory.h` | `class ProviderFactory` | `tests/qt/test_provider_factory.cpp::layerOrderClaudeFullChain` | `factory.consent_missing` |
| Extensions start only after explicit enable | `include/midigenesis/qt/extensions.h` | `class ExtensionHost` | `tests/qt/test_extensions.cpp::discoveryValidationAndExplicitEnable` | - |
| Sandboxed workers have no network or user files | `include/midigenesis/qt/sandbox.h` | `runSandboxed` | `tests/qt/test_sandbox.cpp::networkAndLoopbackDenied` | - |

## Reference: Song workspace format

MG-572. How MidiGenesis stores a song: the folder, the database tables and the migration that created each one, how a
change becomes a version, what happens after a crash, backups, the portable archive, schema upgrades, and the procedure
for getting a song back from a backup. The commands are in the [workspace command line guide](../cli/README.md#reference-song-workspace-command-line); this
guide explains the format they work on.

Every `mg-verify` example below is run by CTest `docs.check` against the built `midigenesis_ws` in an empty scratch
folder, so the output shown is the output you get (generated ids and times are shown as `...`). Behaviour that needs the
studio cites the automated test that exercises it; CTest `docs.round3_guide_mg572` checks that every cited test is
registered, that the schema table below equals the migration files and that every menu name exists.

### The workspace folder

A song workspace is a folder (the studio and the command line both accept any folder name; examples use
`song.mgworkspace`). It must be on a local drive: the database's write-ahead journal needs local shared memory, and
network shares and cloud-sync folders can lose writes or break the lock (ADR
[R3-0001](../lab/engineering/rounds/round3/adr/0001-workspace.md#durability-and-backup)). Use the portable archive to move a song.

| Entry | What it is | Written by |
|---|---|---|
| `workspace.sqlite` | The song: every version, branch, session, task, candidate, proposal and decision | the workspace service only |
| `workspace.sqlite-wal`, `workspace.sqlite-shm` | The database engine's write-ahead journal and its index; part of the database while it is open | the database engine |
| `workspace.lock` | Which program holds the song for writing (`mg.workspace.lock/1`: application, version, start time, session) | the writer that holds the lock |
| `backups/` | Default folder for verified backups (one subfolder per backup) | File menu backup commands |
| `kept-edits/` | Edits that could not be saved, one JSON file per session (`mg.ws.kept_edit/1`); there only until they are stored or discarded | the studio |
| `migration-backups/` | Safety copies made before a schema upgrade (one subfolder per upgrade) | opening an older workspace |

Never copy `workspace.sqlite` alone while the song is open: recent versions can still be in the `-wal` file. Make a
backup or a portable archive instead; both take a consistent copy through the database engine.

#### What is never stored

The workspace holds no credentials, API keys, account e-mail addresses or personal folder paths. A provider is named
only by an opaque profile id. Raw provider transcripts are optional, encrypted with the Windows account's protection,
kept out of the main tables and left out of backups and archives by default (MG-355). Prompts you typed are your own
musical data (prompt history, migration 0008); erasing one keeps a dated empty marker and never removes music.

### Schema by migration

The database is SQLite with `STRICT` tables, `journal_mode=WAL`, `synchronous=FULL` and foreign keys on; every
connection sets and reads these back before use. Identifiers are typed ids (`wsp_`, `brn_`, `rev_`, `ses_`, `tsk_`,
`att_`, `cnd_`, `prp_`, `dec_`, `evt_`, `chk_` followed by a UUID (universally unique identifier) version 7, 40 characters); content is stored once in
`blobs` under its SHA-256 hash. History is never deleted by cascade (`ON DELETE RESTRICT` everywhere). The migration
files in `src/workspace/schema/` are applied in order inside one transaction and each one's SHA-256 is pinned in the
program; a file is never edited, a change is always a new file. The current schema version is **12**.

| Migration | File | Tables created (or `table.column` added) | Purpose |
|---|---|---|---|
| 0001 | `0001_initial.sql` | `schema_migrations`, `workspace`, `blobs`, `branches`, `revisions`, `revision_parents`, `sessions`, `tasks`, `task_dependencies`, `attempts`, `candidates`, `proposals`, `decisions`, `events`, `checkpoints`, `audit`, `view_preferences` | Identity, content store, version graph, AI work records, checkpoints, audit |
| 0002 | `0002_provider_budget.sql` | `provider_budgets`, `provider_attempts` | Durable spending limits and reservations per session and role |
| 0003 | `0003_provider_audit.sql` | `provider_audit` | One audit row per provider request (no request bodies or keys) |
| 0004 | `0004_provider_transcripts.sql` | `transcript_settings`, `provider_transcripts` | Optional encrypted transcripts with expiry |
| 0005 | `0005_request_journal.sql` | `request_journal` | Intent journal: a digest of each request before it is sent |
| 0006 | `0006_request_journal_provider_link.sql` | `request_journal.provider_attempt_id` | Links a journal entry to its budget reservation so a request is charged once |
| 0007 | `0007_history_indexes.sql` | none (indexes only) | Faster history, proposal and decision listings |
| 0008 | `0008_prompt_history.sql` | `prompt_history` | Your musical instructions, recorded when work starts |
| 0009 | `0009_revision_engine_version.sql` | `revisions.engine_version` | The engine version (`midigenesis <version>`) that produced each version; versions saved before it read as unknown |
| 0010 | `0010_revision_build_provenance.sql` | `revisions.build_compiler`, `revisions.build_fp_mode`, `revisions.build_type` | The build that produced each version: compiler and its full version, floating-point mode and build type; versions saved before it read as `unknown` |
| 0011 | `0011_provider_audit_chain.sql` | `provider_audit.chain_hash`, `provider_audit.link_hash` | A hash chain over the provider audit rows, so an edited, removed or reordered row shows in `midigenesis_ws validate`; rows saved before it stay unchained |
| 0012 | `0012_provider_budget_guards.sql` | `provider_budgets.max_call_cost_micros`, `provider_budgets.breaker_threshold`, `provider_attempts.retained_context_tokens` | The highest worst-case cost of one call and the number of failed or uncertain calls in a row after which a budget session sends nothing more, and the context tokens carried into a call; rows saved before it stay empty and are counted as before |

What the main tables hold:

| Table | Holds |
|---|---|
| `workspace` | One row: the workspace identity (`wsp_...`), title, schema version, creation time and program version |
| `blobs` | Content-addressed objects: score, MGL plan, constraints, locks, version envelope, patch, candidate, brief, diagnostic, response, draft |
| `branches` | `main`, drafts and alternatives, each with its head version and the version it was made from |
| `revisions` | Versions: a sequence number, branch, the hashes of score, plan (attached, detached or none), constraints and locks, author, reason and scope, and (from schema 9) the engine version and (from schema 10) the compiler, floating-point mode and build type that produced it |
| `revision_parents` | Parents of each version (more than one for a merge) |
| `sessions`, `tasks`, `task_dependencies`, `attempts` | Composer sessions (guided, collaborative, autonomous), their task graph and each provider attempt with reserved budget and usage |
| `candidates`, `proposals`, `decisions` | Validated musical results, the proposals shown to you and your approve, reject, restore, merge or promote decisions |
| `events`, `audit`, `checkpoints` | Event log, audit log, draft checkpoints |

The full column list is the migration files themselves; CTest `core.workspace_schema_standalone` and
`governance.workspace_schema_oracle` check the schema with the program's validator and with an independent SQLite
oracle.

### How a change becomes a version

- One path for every change: note edits, lock changes, MGL compiles, undo and redo, assistant proposals you approve,
  merges and restores all go through the workspace service. Each request names the version it was prepared against; a
  request against an older version is refused as stale, never merged silently (`core.workspace_service_standalone`).
- One transaction per version: the new version, its content, the decision that produced it and its events are
  committed together or not at all (`core.workspace_atomic_standalone`, `test_workspace_atomic`). Locked notes, tracks
  and chords are checked before every change.
- History is append-only: undo, redo and Edit menu restores add versions; nothing is rewritten.
- One writer per song: the program that holds `workspace.lock` writes; every other program opens the song read-only
  and is told who holds it (`test_workspace_lock`). Reading never takes the lock.
- Manual edits are saved on their own: half a second after the last edit, and at most two seconds after the first one
  of a burst (MG-342). Drafts that are not versions yet (for example the MGL editor text) are checkpointed every
  10 seconds while they change (MG-343). Results that cost money are stored the moment they arrive (MG-339).
- A save that fails (disk full, permission, input/output or corruption error) is sticky: the song is not marked
  saved, paid work pauses, and **Edit > Retry save** tries again (`test_workspace_disk_faults`). The edits stay in the window.
- A save that is refused, for example because the song has a newer version, never overwrites that version. Edits stay in the window
  when something the person clicked started the save (`test_refused_edit_stays`); the automatic save takes them back and names
  them (`test_refused_edit_told`). The [professional guide](../guides/professional.md#versions-and-branches) has the details.

### After a crash

When a song was not closed normally, the studio checks it before anything is written. It reports the stored head,
the latest checkpoint and its drafts, tasks that were running and proposals waiting for you, and offers Recover, Open
read-only or Export. Recover marks requests that may have been sent as uncertain and tasks that were running as
interrupted; it never resends a request, resumes a task or deletes anything. Typed text that is not part of a version comes back
from the newest record that holds text, also when a later record (Pause, for example) holds none; the studio says when it was
saved, by which AI session if that is known, and names text that can't be read (`core.saved_text_origin.*`,
`gui.saved_text_offered.*`). Edits that could not be saved are then offered
from `kept-edits/` (`core.mg4370_kept_edits`, `test_mg4370_unsaved_edit_survives`; `core.workspace_recovery_standalone`,
`test_studio_recovery`; killed child processes in `test_workspace_crash`). Process
termination at every commit step is tested (`test_workspace_powerloss` simulates the abrupt stop); a real power cut is
not claimed.

### Backups

**File > Back Up Now**, **File > Create Named Backup...** and scheduled backups each write one folder under
`backups/`, named `<UTC time>-<8 hex>`, holding exactly `backup.sqlite` and `manifest.json` (`mg.backup/1`). The copy
is taken by the database engine (`VACUUM INTO`), never by copying the live file; transcripts are scrubbed from the copy
by default. Before the folder appears it is checked: integrity, foreign keys, every stored object re-hashed, the
summary (workspace id, branches and heads, every version id, object digest, counts, full history description)
recomputed from the copy and compared with the manifest (`test_workspace_backup`).

Scheduled backups run when the song is open and the interval has passed (default every 24 hours, keep 7, at most
1 GiB). Rotation removes only scheduled backups, oldest first, never the newest one and never a backup that holds the
only copy of a version; manual and named backups are never removed. **File > Backup Status...** shows the last
success, a failure that stays visible until the next success, and when the next backup is due
(`core.workspace_backup_schedule_standalone`, `test_studio_backup`).

### Portable archive

**File > Export Portable Archive...** writes one `.mgarchive` file: a ZIP file with stored (uncompressed) entries in
this order: `mgarchive.json` (`mg.archive/1` manifest with the SHA-256 and size of every other entry),
`backup/manifest.json`, `backup/backup.sqlite` (a verified backup of the whole history) and optional `assets/<name>`
files with the licence statement you give for each (`test_workspace_archive`). Transcripts are excluded by default.
Limits: below 4 GiB, no encryption. The studio does not compress. `midigenesis_ws export DIR --out FILE.mgarchive --compact`
writes compressed entries; MidiGenesis versions from before 21 December 2026 cannot import such a file.

**File > Import Portable Archive as New Workspace...** always creates a new workspace; it never merges into an
existing song. Before anything is extracted it refuses entries whose names could leave the target folder or name a
device, links, duplicate names, entries compressed with another method than the usual one of ZIP files, size or ratio claims that do not add up, a damaged or altered
manifest and archives from a newer schema (`core.workspace_archive_import_standalone`); then the backup inside is
verified like any backup (`test_workspace_archive_import`). A refused import leaves no folder behind.

### Schema upgrades

Opening a workspace made by an earlier MidiGenesis version for writing upgrades it in one transaction. The studio asks first, whichever
way the song is opened (`test_mg5235_ask_before_upgrade`); without the person's yes the song isn't opened and its file isn't changed.
A command that writes, backs up or archives the song doesn't ask; it writes one line to stderr with the folder of the copy.
Before the first upgrade statement the program writes a safety copy to `migration-backups/pre-v<from>-to-v<to>-<UTC time>-<8 hex>/`
(`backup.sqlite` plus `manifest.json`, `mg.migration-backup/1`) and verifies it. A failure or a killed process at any
statement leaves the workspace at its old version with every row (`core.workspace_migration_safety_standalone`,
`test_workspace_migration`). A song whose record of earlier upgrades was changed is refused (`ws.schema.pin`) before the
safety copy and the first statement, so nothing in it changes (MG-4947). Safety copies are never removed by the program. An older workspace is never upgraded
through a read-only opening: that opening is refused until the song is opened once for writing. A workspace from a newer MidiGenesis is refused
and left unchanged; this version cannot know what a newer layout means. **File > Restore Backup as New Workspace...** and
`midigenesis_ws restore` make a new song from a safety copy (`test_restore_upgrade_copy`); how to get a song back into an older
version is in [Troubleshooting](../guides/troubleshooting.md#an-older-version-of-midigenesis-doesnt-open-my-song-any-more).

### Restore procedure

Use this when `health` or `validate` reports damage, or when you want an earlier state of the whole song back as a
separate copy. To go back to an earlier version inside a healthy song, use **Edit > Restore version...** instead; it
adds a new version and removes nothing.

1. Check the song: run `midigenesis_ws health DIR`. An older format alone is not damage: `health`
   names the format, says what it could not check yet and exits 0. Exit 5 means the stored data is damaged or could not be
   checked; exit 7 means saving is refused for space or read-only reasons (free space or close the other program, then
   run it again; no restore needed), or that a newer MidiGenesis wrote the song.
2. Keep the damaged folder exactly as it is. Close the song in the studio. Nothing in MidiGenesis repairs a workspace
   in place, and the restore below never opens the original for writing.
3. If you need the last state that still reads, copy it out first: `midigenesis_ws export DIR --out rescue.mgproj`
   (add `--revision` or `--branch` to pick an intact version). The export is a copy, never a second master. A damaged song
   of an older format is exported from an upgraded temporary copy, and the song itself stays as it is; commands that write refuse
   it, so do not try to upgrade it first (MG-4961).
4. Pick the source: a backup folder listed by **File > Backup Status...**, or a `.mgarchive` file.
5. Restore into a new folder: **File > Restore Backup as New Workspace...** or **File > Import Portable Archive as New Workspace...**.
   The backup is verified first (manifest, file hash and size, integrity, foreign keys, every object
   re-hashed, every version decoded); an altered, truncated or newer-schema backup is refused and nothing is created
   (`test_workspace_restore`, `test_studio_restore`, `test_workspace_archive_import`).
6. Check the new folder: `midigenesis_ws validate NEWDIR` must print `no problems found`, and
   `midigenesis_ws history NEWDIR` lists the versions you expect.
7. Open the new folder with **File > Open...** and continue there. The restored song keeps the workspace identity of
   the backup, so the song library may list two copies; `midigenesis_ws library resolve` lets you choose and
   `library forget` removes an entry without touching any folder.

### Examples

Create a song, read it and check it. `info` names the schema version the workspace uses (11, the current one) and
whether another program is editing it:

```mg-verify
$ midigenesis_ws create song.mgworkspace --title "Format demo"
created workspace wsp_...
$ midigenesis_ws info song.mgworkspace
workspace wsp_...
title     Format demo
schema    12 (written by ...)
branches  1
main [main] head rev_...
latest    #1 rev_... by system at ... on main
in use    no
$ midigenesis_ws history song.mgworkspace
#1 rev_... system - workspace created
$ midigenesis_ws validate song.mgworkspace
checked 1 branches and 1 versions
no problems found
$ midigenesis_ws health song.mgworkspace
integrity  ok
last save  #1 rev_... by system at ... on main
read-only  none
can save   yes
nothing was changed by this check
```

Import a MIDI file as a new song, list its history and export a copy. The import is version 2 on top of the version
that created the workspace; a second export to the same file is refused (exit 7) and changes nothing:

```mg-verify
$ midigenesis mgl compile examples/morning_canon.mgl --seed 303 --out morning_canon.mid
wrote morning_canon.mid tracks=4 notes=144 bars=8 seed=303
$ midigenesis_ws import morning_canon.mid --into canon.mgworkspace --title "Canon"
imported midi morning_canon.mid as version #2 of workspace wsp_...
the source files were not changed
$ midigenesis_ws history canon.mgworkspace --limit 5
#2 rev_... user - import midi morning_canon.mid
#1 rev_... system - workspace created
$ midigenesis_ws export canon.mgworkspace --out canon.mid --format mid
exported version #2 rev_... as mid (...)
$ midigenesis_ws export canon.mgworkspace --out canon.mid --format mid
error: ws.cli.exists: the target file already exists and was not changed; pass --overwrite to replace it
[exit 7]
```

Write refusal while another program holds the lock (exit 7, holder named, nothing written) is tested with a real second
process by CTest `workspace.ws_cli_process`; damaged-copy validation (exit 5) by `test_ws_cli`.

### Related

- [Workspace command line](../cli/README.md#reference-song-workspace-command-line): every `midigenesis_ws` command and exit code.
- [Troubleshooting](../guides/troubleshooting.md).
- [ADR R3-0001](../lab/engineering/rounds/round3/adr/0001-workspace.md): why one SQLite workspace, durability and identity rules.
- AI composer sessions, privacy and the developer architecture have their own guides (MG-575..MG-577).
