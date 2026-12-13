# Architecture: layers, portability and decisions

First the layers and the portability audit, then the eight decisions behind the rules in `docs/architecture/dependency-rules.json`. `mg_repo_check architecture` reads
the decisions: each one starts with
the comment line `decision: <name>`, and the rule file cites that name. Every decision
needs the parts Status, Context, Decision, Consequences and Rules, and lists the ids of its rules.

## Architecture boundaries (MG-009)

Checked against the code 2026-12-04. The diagram below is the original MG-009 picture; the MG-143 layer table and the
ADR list below are kept current, and the machine-readable layer contract is [dependency-rules.json](../../../architecture/dependency-rules.json).

For the Studio 2.0 picture (workspace service, command layers, state graphs, render backends, extension contracts and
every dependency rule with its ADR), see the [developer architecture guide](../guides/developer-architecture.md).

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

### Layers (MG-143)

MG-143 adds the Music Genesis Language, composer orchestration, provider transport and an MCP tool
service. The layer contract is machine-readable in [dependency-rules.json](../../../architecture/dependency-rules.json) and
enforced by `mg_repo_check architecture` (CTest `governance.architecture`, every preset).

| Layer | Contents | May depend on |
|---|---|---|
| core (`mg_core`) | core, midi, theory, generators, ai, analysis, evolution, export, **mgl**, **orchestration state**; since Studio 2.0 also workspace, pianoroll, timeline, arrange, shell and composer (`MG_CORE_MODULES` in src/CMakeLists.txt) | nothing outside the core; no Qt, no network headers |
| service (`mg_qtsupport`) | provider transport, credentials, network policy (MG-139), workers, playback, library, extensions | core |
| tool service (`mg_mcp`, `midigenesis_mcp`) | MCP stdio server, no listening socket by default | core only (configure fails if `mg_mcp` links more than `mg_core`); never the service, the studio or Qt |
| storage (`mg_workspace_qt`) | Qt Sql workspace store and project lock (ADR 0008) | core, Qt Core and Qt Sql |
| workspace CLI (`mg_ws_cli`, `midigenesis_ws`, `midigenesis_ws_mcp`) | workspace command line and workspace MCP server (ADR 0008) | core, storage, `mg_mcp`, `mg_studio_cli`; no Qt Widgets, Gui or Network |
| studio (`mg_gui`, `midigenesis_studio`) | Qt Widgets application | core, service, `mg_mcp`, storage |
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

## Portability audit (MG-132)

Audit snapshot of 2026-11-29 (MG-132); spot-checked against the code 2026-12-04: line numbers and the core
findings below were corrected, the rest was not re-audited.

**Release target: native Windows x64, MSVC, CMake presets, Qt 6 `msvc20xx_64`. This is the only
platform that is built and tested.** Nothing in this document was compiled, linked or run on macOS,
Linux, iOS or iPadOS; no WSL, MinGW, Clang-on-Linux or cross toolchain was used or substituted for the
Windows build. Statements about other platforms are the result of reading the source, not of a build.

Audit date: 2026-11-29, by grep over `src/`, `include/`, `plugins/`, `tests/`, `cmake/`, the top-level
`CMakeLists.txt` and `CMakePresets.json`. Search terms: `windows.h`, `_WIN32`, `_MSC_VER`, `WIN32`,
`psapi`, `userenv`, `sddl`, `AppContainer`, `JobObject`, `CreateProcess`, `HANDLE`, `wchar_t`/`wstring`,
`#pragma comment`, `__declspec`, `.exe`, `QProcess`, `QStandardPaths`, `QSettings`, `Q_OS_`, `OpenGL`.

### Findings in the code

| Location | What is Windows-specific | Guarded? |
|---|---|---|
| `src/qt/sandbox.cpp` (MG-096) | Entire isolation backend: `windows.h`, `sddl.h`, `userenv.h`, `#pragma comment(lib, "userenv.lib"/"advapi32.lib")`, AppContainer profile (`CreateAppContainerProfile`, `GetAppContainerFolderPath`), Job Object limits (`CreateJobObjectW`, `SetInformationJobObject`, `TerminateJobObject`), `CreateProcessW` with `PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES`, staged `run/w<pid>_<n>.exe` name | Yes: `#ifdef _WIN32`; the `#else` branch returns `sandbox.unavailable` ("isolation unavailable on this platform; refusing to run") — fail-closed, never runs unsandboxed |
| `include/midigenesis/qt/sandbox.h` | Comments describe the AppContainer design; API itself is Qt types only | n/a (portable API) |
| `src/export/package.cpp:541` | `_MSC_FULL_VER` recorded in the reproducibility manifest | Yes: `#ifdef _MSC_VER`; other compilers simply omit the field |
| `src/export/package.cpp:123` | File-name sanitiser strips Windows-reserved characters (`<>:"/\|?*`) | Portable (conservative on every OS) |
| `include/midigenesis/core/fs.h` | UTF-8 ↔ `std::filesystem::path` via `char8_t` (`u8string`) — avoids the Windows ANSI code page | Portable C++20; on POSIX it is a plain byte copy |
| `src/evolution/campaign.cpp` (added after the audit) | `windows.h`, `GetProcessTimes` for campaign CPU time, `gmtime_s` | Yes: `#ifdef _WIN32`, with `gmtime_r` in the `#else` branch |
| `src/cli/studio_core_host_main.cpp` (MG-662, after the audit) | `wmain`, `_setmode` binary stdio (`io.h`, `fcntl.h`) | Yes: `#ifdef _WIN32` |
| `src/gui/CMakeLists.txt` | `qt_add_executable(midigenesis_studio WIN32 ...)` (GUI subsystem) | Ignored by CMake on non-Windows; needs `MACOSX_BUNDLE` + Info.plist for macOS |
| `src/qt/worker.cpp`, `src/qt/extensions.cpp` | Out-of-process workers/extensions via `QProcess` | Portable on desktop Qt; **`QProcess` is unavailable on iOS/iPadOS** |
| `plugins/sample_extension/extension.json` | `"executable": "sample_extension.exe"` | Data, not code: per-platform manifests needed |
| `src/gui/mainwindow.cpp` | `QStandardPaths::AppLocalDataLocation`, `QSettings` | Portable Qt APIs (map to `~/Library/...`, `~/.local/share/...`, app sandbox container) |
| `tests/tools/adversarial_worker.cpp` | `winsock2.h`, `windows.h`, `CreateProcessA`, `#pragma comment(lib, "ws2_32.lib")` — attack payload for the sandbox tests | **No guard**: built unconditionally when `MIDIGENESIS_BUILD_QT=ON`; a non-Windows test build would fail here |
| `tests/qt/test_sandbox.cpp`, `test_worker_host.cpp`, `test_extensions.cpp` | `.exe` names, `Z:/` drive paths | Test data; expectations are Windows-only |
| `tests/CMakeLists.txt` | Test `ENVIRONMENT` prepends Qt to `PATH` with an escaped `;` separator | Windows DLL search; POSIX would use rpath / `LD_LIBRARY_PATH` / `DYLD_*` |
| `cmake/MidiGenesisCompilerFlags.cmake` | MSVC branch: `/W4 /permissive- /utf-8 /Zc:__cplusplus /Zc:preprocessor /EHsc /bigobj /Brepro /wd4251`, `/WX`, defines `NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS`, `/Brepro` link and librarian options | Yes: `if(MSVC)`; an `else()` branch already sets `-Wall -Wextra -Wpedantic [-Werror]` (untested). No equivalent of `/Brepro` is set for other toolchains (reproducibility would need `-ffile-prefix-map`, `SOURCE_DATE_EPOCH`, linker build-id policy) |
| `cmake/MidiGenesisAbiCheck.cmake` | Refuses MinGW and 32-bit kits, warns on non-`msvc20xx_64` prefixes | Applied to whatever Qt prefix is found; a macOS/Linux Qt kit would produce a "not a standard msvc20xx_64 kit" **warning**, not a failure |
| `cmake/MidiGenesisQt.cmake` | Default kit discovery globs `%SystemDrive%/Qt/6.*/msvc20*_64` | Inside `if(WIN32)`; other platforms rely on `CMAKE_PREFIX_PATH`/`QTDIR` |
| `CMakeLists.txt` | Warns when `NOT WIN32 OR NOT MSVC` ("unsupported portability experiments"); fatal only for 32-bit MSVC | Does not block other toolchains |
| `CMakePresets.json` | All presets: Visual Studio 18 2026 / 17 2022 generators, `architecture: x64`, `condition: hostSystemName == Windows` | Windows-only by design; other platforms need new presets |
| `cmake/MidiGenesisInstall.cmake` | `InstallRequiredSystemLibraries` (VC++ runtime), `qt_generate_deploy_app_script` (windeployqt), CPack `ZIP` named `-win64`, `bin/` layout with DLLs beside the exe | Deploy script exists on macOS (macdeployqt) and Linux (Qt 6.5+), but layout, runtime and package generator are Windows-shaped |
| `cmake/gate.cmake`, `cmake/agent_slot.cmake`, `cmake/build_token.cmake` | Gate runner (`cmake --workflow --preset gate`), warm build slots and build tokens | Portable CMake scripts (MG-841, MG-842, MG-869 removed the PowerShell runners); the ledger tool `mg_ledger` is portable C++; the release tools (`mg_repo_check check-package`, `sbom`, `cmake/check_package.cmake`, MG-856) are portable C++/CMake, though the package check looks for Windows DLL names |

At the 2026-11-29 audit no Windows API, `windows.h`, `_WIN32` guard, `wchar_t` API, `psapi` or `#pragma comment`
appeared in `mg_core` (`src/core`, `midi`, `theory`, `generators`, `analysis`, `evolution`, `export`, `ai`) or in the
CLI. Since then `src/evolution/campaign.cpp` uses `windows.h` behind `#ifdef _WIN32` (see the table above).
`psapi` is not used anywhere. The core links no Qt (MG-009, proven by the `windows-msvc-core` preset).

### Component table

| Component | Portable? | Windows-specific parts | What a macOS / Linux / iOS-iPadOS port would need |
|---|---|---|---|
| `mg_core` (core, midi, theory, generators, analysis, evolution, export, ai) | Yes by inspection (ISO C++20 + STL, `std::filesystem`, UTF-8 paths via `fs.h`) | Only the guarded `_MSC_FULL_VER` field | Compile with Clang/GCC (libc++ / libstdc++ with full C++20 `<filesystem>`, `char8_t`); fix any new warnings under `-Wall -Wextra -Wpedantic -Werror`; confirm byte-identical outputs (deterministic RNG and SMF writer do not depend on `long` size or locale — must be re-proven by the golden tests on each platform) |
| `midigenesis` CLI | Yes by inspection | none | Same as core. Usable on iOS only as an embedded library, not a CLI |
| `mg_qtsupport` LLM client, SQLite library, playback, worker host, extensions | Desktop: yes (Qt Network/Sql/Multimedia/Concurrent); iOS: partial | none, except it hosts the sandbox | macOS/Linux: works with the platform Qt kit. iOS/iPadOS: no `QProcess`, so workers and extensions must become in-process (or be dropped); loopback LLM endpoint subject to App Transport Security exceptions for `http://127.0.0.1`; audio via Qt Multimedia's AVFoundation backend |
| `mg_qtsupport` sandbox (MG-096) | **No** (Windows-only backend; fail-closed elsewhere) | AppContainer, Job Objects, `CreateProcessW`, userenv/advapi32 | macOS: `sandbox-exec`/App Sandbox entitlements or a separate signed helper with `com.apple.security.app-sandbox` and no network entitlement, plus `setrlimit`. Linux: user namespaces + seccomp-bpf + cgroups v2 (e.g. bubblewrap-style) with no network namespace. iOS/iPadOS: no subprocesses — untrusted generators cannot be supported; keep the feature disabled |
| `mg_gui` / `midigenesis_studio` (Qt Widgets) | Desktop: yes by inspection; iOS: not suitable | `WIN32` executable flag | macOS: `MACOSX_BUNDLE`, Info.plist, icon, codesigning/notarisation, macdeployqt. Linux: desktop file, icon, AppImage/Flatpak or distro packaging. iOS/iPadOS: Qt Widgets is not a touch-first UI; a Qt Quick front end over `mg_core` would be needed |
| Sample extension | Code yes (stdio JSON lines) | manifest names `sample_extension.exe` | Per-platform manifest (`executable` without `.exe`), executable bit, and codesigning on macOS; not possible on iOS |
| Build system (CMake, presets, flags, ABI check) | CMake logic mostly guarded | VS generators, x64 architecture, MSVC flags, `msvc20xx_64` ABI policy, Windows Qt discovery | New presets (Ninja + Clang on macOS/Linux; Xcode generator + Qt for iOS toolchain), a reproducibility flag set for Clang/GCC, an ABI policy for `macos`/`gcc_64`/`ios` Qt kits instead of the current warning |
| Tests | Core and most QtTest suites yes by inspection | `adversarial_worker.cpp` (unguarded Win32), sandbox/worker/extension tests using `.exe` and `Z:/` paths, PATH-based Qt lookup | Guard or port the adversarial worker, make executable names/paths platform-neutral, mark sandbox tests Windows-only or add per-OS backends, set rpath for Qt |
| Packaging (install, CPack, `cmake/check_package.cmake`) | No | VC++ runtime install, windeployqt layout, `-win64` ZIP, DLL checks | macOS: `.app` + DMG via macdeployqt and notarisation; Linux: AppImage/Flatpak/deb; iOS: Xcode archive and App Store/TestFlight. Each needs its own SBOM run and license review (MG-133) — e.g. Qt for iOS is statically linked, which changes the LGPL relinking obligation substantially |
| Governance tooling (`mg_repo_check`, `mg_ledger`, `cmake -P` scripts) | Yes (standard C++20 and CMake; `governance.r6_tooling_portable`, `governance.r6_no_python_tooling`) | `mg_repo_check`'s offline probe observer (allowlisted Win32 file) | Build with the platform's C++20 compiler; the offline observer needs a per-OS backend |

### Constraints kept by the current code (do not regress)

- `mg_core` must stay free of Qt; platform code in it stays behind `#ifdef _WIN32` with a portable `#else` branch
  (the original rule allowed no `windows.h` at all; `src/evolution/campaign.cpp` is the current exception).
- Paths cross the core boundary as UTF-8 `std::string` and are converted only through `core/fs.h`.
- Platform-specific services live in `mg_qtsupport` behind portable interfaces; unsupported platforms must
  fail closed (as the sandbox does), never silently degrade security.
- No WSL/MinGW/Cygwin build may stand in for the Windows release build; MinGW kits are refused at configure.

### Status

Portability audit only. Windows x64 MSVC remains the sole release target; no other platform has been
built, tested or is supported. A port is future work and requires its own feature specification, build
evidence and license review.

<!-- decision: 0001-qt-free-network-free-core -->
## ADR 0001: The composition core is Qt-free and network-free

Note (2026-12-04): since Studio 2.0 `mg_core` also builds workspace, pianoroll, timeline, arrange, shell and composer (`MG_CORE_MODULES` in src/CMakeLists.txt); ADR 0008 extends the core layer to them.

### Status
Accepted (2026-11-30, MG-143)

### Context
The constitution requires an offline, deterministic core that builds without Qt, GPUs, models or a network. Later work adds language-model providers, which tempts direct network code in composition logic.

### Decision
`mg_core` (core, midi, theory, generators, ai, analysis, evolution, export, mgl, orchestration) includes no Qt headers, no operating-system network headers and links no Qt library, directly or transitively. Network access exists only in the Qt service layer behind the MG-139 policy.

### Consequences
The core builds in the `windows-msvc-core` preset and can be reused headless (CLI, tool service). Provider calls from core logic go through an interface implemented outside the core (ADR 0003).

### Rules
- core-no-qt
- core-no-network
- core-links-no-qt

<!-- decision: 0002-mgl-in-core -->
## ADR 0002: MGL lives in the core

### Status
Accepted (2026-11-30, MG-143)

### Context
The Music Genesis Language (MG-147..166) parses, validates and compiles to the canonical Composition. It must run in the CLI, the tool service and the studio, and in tests without Qt.

### Decision
MGL is part of `mg_core` (`src/mgl`, `include/midigenesis/mgl`). It may use core modules (score, time, theory, generators registry) and must not include service, studio or tool-service headers.

### Consequences
One deterministic compiler for every front end; MGL never performs I/O beyond what callers pass in.

### Rules
- core-no-outer-layers

<!-- decision: 0003-orchestration-state-in-core -->
## ADR 0003: Orchestration state and role contracts live in the core

### Status
Accepted (2026-11-30, MG-143)

### Context
Composer orchestration (MG-202..221) holds composition state, role contracts, proposals and revision logic, and needs a language model for some roles.

### Decision
State, role contracts, typed proposals and conflict resolution are Qt-free core code. Model calls happen only through an abstract provider interface declared in the core and implemented in the service layer (MG-167); core code must not include transport headers.

### Consequences
Orchestration is testable with deterministic mock providers in the core preset; real providers are injected by the studio, CLI or tool service.

### Rules
- orchestration-no-transport

<!-- decision: 0004-provider-transport-in-service-layer -->
## ADR 0004: Provider transport lives in the Qt service layer

Note (2026-12-04): the optional visualiser host `midigenesis_visualhost` (src/visualhost, MG-296) is a service-layer process: it links `mg_qtsupport` and Qt Gui (OpenGL context only), never the studio, Qt Widgets, the tool service or the storage adapter.

### Status
Accepted (2026-11-30, MG-143)

### Context
Claude Messages API, local OpenAI-compatible endpoints, credentials and the networking policy need Qt Network, TLS and settings storage.

### Decision
`mg_qtsupport` owns provider transport, credentials, network policy, workers, playback and the library. It may depend on the core, never on the studio (no widgets) or the tool service.

### Consequences
The same transport serves the studio and the tool service; GUI concerns stay in the studio.

### Rules
- service-no-studio
- service-links-no-studio
- visualhost-no-studio
- visualhost-links-no-studio

<!-- decision: 0005-mcp-tool-service-process -->
## ADR 0005: The MCP tool service is a separate process without GUI

Note (2026-12-04): `midigenesis_mcp` links only `mg_mcp`, which links only `mg_core` (configure-time check in src/CMakeLists.txt); it does not use the service layer. The workspace MCP server `midigenesis_ws_mcp` belongs to the wscli layer (ADR 0008).

### Status
Accepted (2026-11-30, MG-143)

### Context
Claude Desktop/Code connect to MidiGenesis tools over MCP stdio (MG-182..201). A GUI dependency would make the server heavy and risky; a listening socket would widen the attack surface.

### Decision
`midigenesis_mcp` is a separate executable linking the core and, where needed, the service layer; it never links the studio or Qt Widgets/Gui and opens no listening socket by default.

### Consequences
The tool service runs headless and can be sandboxed; GUI-only features are not exposed as tools.

### Rules
- toolservice-no-studio
- toolservice-links-no-studio

<!-- decision: 0006-cli-and-studio-composition -->
## ADR 0006: The CLI depends on the core only; the studio composes all layers

Note (2026-12-04): the studio (`mg_gui`) now links `mg_qtsupport`, `mg_mcp` and `mg_workspace_qt`; the Qt-free studio command family (`mg_studio_cli`, host `midigenesis_studio_core`, MG-662) links only `mg_core` and `mg_mcp`.

### Status
Accepted (2026-11-30, MG-143)

### Context
The CLI must work in headless and Qt-free builds; the studio integrates every capability.

### Decision
The `midigenesis` CLI links and includes only the core. The studio (`mg_gui`, `midigenesis_studio`) may depend on the core, the service layer and Qt Widgets.

### Consequences
Every CLI feature is available in the Qt-free core build; provider features in the CLI, if ever added, require a new ADR.

### Rules
- cli-core-only
- cli-links-core-only
- studio-cli-links-core-mcp-only

<!-- decision: 0007-unified-provider-factory -->
## ADR 0007: One provider factory for every outbound model request

### Status
Accepted (2026-11-30, MG-482)

### Context
Before MG-482, each studio feature assembled its own provider chain (compose with Claude, compose with a local
server, the composer session, the provider studio check, the Models connection test, and the developer smoke and
hybrid-run tools). Some chains lacked the privacy filter, the budget or the audit. A new feature could construct an
adapter directly and skip any of them (SSRF guidance: one choke point, S401; failover policy: S400).

### Decision
`mg::qt::ProviderFactory` (src/qt/provider_factory.cpp) is the only production code that constructs
`ClaudeMessagesProvider` and `OpenAiCompatibleProvider`. Every chain is, outermost first: validation -> audit ->
privacy -> budget -> consent gate (when a store is given) -> account failover (Claude, 401/403 only) -> optional inner
guard -> adapter. The adapter's guarded transport (src/qt/llm.cpp) is the only code that creates Qt network objects
(S402). A provider that requires consent is refused unless a gate or an embedded consent check is present. Loopback
local endpoints need none (MG-171).

### Consequences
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

MG-654 amendment (owner decision 2026-12-04): `src/cli_ws/mcp_main.cpp` is on the allow list of
consent-grant-user-sites-only. It is not a provider consent site: it grants only the MCP `project.mutate` capability, and
only from the person's own `midigenesis_ws_mcp --grant-merge BRANCH` launch flag, so that `song.merge` and `song.promote`
can merge into that branch as the person. Without the flag nothing is granted.

### Rules
- provider-adapter-factory-only
- network-objects-transport-only
- consent-grant-user-sites-only

<!-- decision: 0008-workspace-single-authority -->
## ADR 0008: One authority for song versions and checked workspace boundaries

### Status
Accepted (2026-11-30, MG-336)

### Context
Studio 2.0 moved the song into one workspace database owned by the workspace service (ADR R3-0001,
docs/lab/engineering/rounds/round3/adr/0001-workspace.md). The studio document, MGL editor, workbench, composer session, workspace command line,
legacy import and the assistant host (MCP) all change music, and each must do so through the service's single
compare-and-commit path; a second code path that writes versions would bring back the stale-overwrite class the
workspace removes. The new modules (workspace contracts, piano-roll and timeline models, the Qt Sql storage adapter
and the workspace command-line programs) were not yet covered by the MG-143 dependency rules. Architecture checks that
run in every gate are a form of fitness function: an automated, objective test of an architectural property (S596).

### Decision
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

#### Amendment 2026-12-12 (MG-1196 T011, owner decision option A)
Owner, PM session 2026-12-12 10:16 EST, on the MG-1196 question (A: link the studio command line to the network, B: a
separate local host, C: a narrower scope): "Link studio to network".

`mg_ws_cli` and `midigenesis_ws` may link the service layer (`mg_qtsupport`), and one file, `src/cli_ws/studio_host.cpp`,
may include its provider factory and provider settings headers (rule `wscli-no-gui-network`, `allow_includes`), for one call: `studio critique s5a` to `local:qwen`. Consent is checked first, the network
mode is local-only (loopback), redirects are refused, and there is one request with no retry and no other provider.
Every other service header, and network, Widgets and Gui headers, stay forbidden in the whole layer, and `midigenesis_ws_mcp` still links no
network or service code.

### Consequences
A new front end must call the service (directly or through the shared command contract) and is caught by the checks
otherwise; a new kind of change needs an inventory row. Tests and test tools may still construct stores directly to
exercise them. The rules cover production sources under src/ and include/.

### Rules
- storage-no-gui-network
- wscli-no-gui-network
- storage-links-core-sql-only
- wscli-links-no-gui-network
- wscli-links-no-gui
- workspace-writes-service-only
- workspace-open-hosts-only
