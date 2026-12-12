# Portability audit (MG-132)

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

## Findings in the code

| Location | What is Windows-specific | Guarded? |
|---|---|---|
| `src/qt/sandbox.cpp` (MG-096) | Entire isolation backend: `windows.h`, `sddl.h`, `userenv.h`, `#pragma comment(lib, "userenv.lib"/"advapi32.lib")`, AppContainer profile (`CreateAppContainerProfile`, `GetAppContainerFolderPath`), Job Object limits (`CreateJobObjectW`, `SetInformationJobObject`, `TerminateJobObject`), `CreateProcessW` with `PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES`, staged `run/w<pid>_<n>.exe` name | Yes: `#ifdef _WIN32`; the `#else` branch returns `sandbox.unavailable` ("isolation unavailable on this platform; refusing to run") — fail-closed, never runs unsandboxed |
| `include/midigenesis/qt/sandbox.h` | Comments describe the AppContainer design; API itself is Qt types only | n/a (portable API) |
| `src/export/package.cpp:541` | `_MSC_FULL_VER` recorded in the reproducibility manifest | Yes: `#ifdef _MSC_VER`; other compilers simply omit the field |
| `src/export/package.cpp:123` | File-name sanitiser strips Windows-reserved characters (`<>:"/\|?*`) | Portable (conservative on every OS) |
| `include/midigenesis/core/fs.h` | UTF-8 ↔ `std::filesystem::path` via `char8_t` (`u8string`) — avoids the Windows ANSI code page | Portable C++20; on POSIX it is a plain byte copy |
| `src/evolution/campaign.cpp` (added after the audit) | `windows.h`, `GetProcessTimes` for campaign CPU time, `gmtime_s` | Yes: `#ifdef _WIN32`, with `gmtime_r` in the `#else` branch |
| `src/cli/studio/studio_core_host_main.cpp` (MG-662, after the audit) | `wmain`, `_setmode` binary stdio (`io.h`, `fcntl.h`) | Yes: `#ifdef _WIN32` |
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

## Component table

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

## Constraints kept by the current code (do not regress)

- `mg_core` must stay free of Qt; platform code in it stays behind `#ifdef _WIN32` with a portable `#else` branch
  (the original rule allowed no `windows.h` at all; `src/evolution/campaign.cpp` is the current exception).
- Paths cross the core boundary as UTF-8 `std::string` and are converted only through `core/fs.h`.
- Platform-specific services live in `mg_qtsupport` behind portable interfaces; unsupported platforms must
  fail closed (as the sandbox does), never silently degrade security.
- No WSL/MinGW/Cygwin build may stand in for the Windows release build; MinGW kits are refused at configure.

## Status

Portability audit only. Windows x64 MSVC remains the sole release target; no other platform has been
built, tested or is supported. A port is future work and requires its own feature specification, build
evidence and license review.
