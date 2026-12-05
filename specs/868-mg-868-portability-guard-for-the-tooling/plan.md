# Implementation Plan: Portability guard for the tooling

**Branch**: `feat/mg-868-tooling-portability-guard` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/868-mg-868-portability-guard-for-the-tooling/spec.md`

## Summary

Add the repository check `tooling-portable` to the `mg_repo_check` program and register it as CTest
`governance.r6_tooling_portable` (the scan of the repository) and `governance.r6_tooling_portable_selftest` (planted
hits and planted non-hits). The check lexes each guarded file (C++ or CMake) so comments and C++ string literals are
not scanned, applies nine hit rules, and compares the hits with an explicit file allowlist kept in the check's source.

## Technical Context

**Language/Version**: C++20 (MSVC 2022 x64), CMake 3.28+ and CTest
**Primary Dependencies**: standard library only, plus the existing `mg_repo_check` helper layer (file list, Reporter,
TempTree, runCaptured); no Qt, no network, no process start
**Storage**: none (reads files; writes nothing to the repository; the self-test writes only to its TempTree)
**Testing**: CTest through `mg_add_repo_check` (cmake/RepoCheckDriver.cmake passes the `git ls-files` list)
**Target Platform**: Windows x64 (the check itself is portable C++)
**Project Type**: repository tooling (one subcommand of an existing program)
**Performance Goals**: under 5 s on the repository (about 470 guarded files); hand-written lexers, std::regex only on
short tokens
**Constraints**: Qt-free, offline, standard C++20; the check must pass its own rule (it is under tools/)
**Scale/Scope**: one new source file, one batch registration file, one parity record, one pointer comment

## Design

### Guarded files (from the file list; `listFiles`)

| Area | Selection | Lexer |
|---|---|---|
| `tools/**` | C++ (`.cpp .cc .cxx .h .hpp .hh .ipp .inl`), CMake (`CMakeLists.txt`, `*.cmake`, `*.cmake.in`), script files | C++ / CMake |
| `tests/oracles/**` | same | C++ / CMake |
| `cmake/*.cmake` | top level only (so `cmake/owner/` is out of scope) | CMake |
| CTest drivers | every CMake file under `tests/`; C++ under `tests/repo_check/drivers/` | CMake / C++ |
| any guarded area | `.ps1 .psm1 .psd1 .bat .cmd .vbs` | file rule only |

### Rules

| Id | Language | Hit |
|---|---|---|
| `win-header` | C++ | `#include <x>` / `"x"` whose base name (case-insensitive) is a Windows or COM header: windows.h, winsock2.h, ws2tcpip.h, iphlpapi.h, tlhelp32.h, psapi.h, shellapi.h, shlobj.h, shlwapi.h, objbase.h, combaseapi.h, comdef.h, comutil.h, comip.h, oleauto.h, ole2.h, wincrypt.h, winreg.h, winbase.h, winuser.h, wtypes.h, processthreadsapi.h, synchapi.h, winternl.h, atlbase.h, atlcomcli.h, wrl.h, wbemidl.h, winhttp.h, wininet.h, dbghelp.h, userenv.h (CRT headers such as io.h and direct.h are not Windows API headers) |
| `import-directive` | C++ | `#import` or `#using` directive (COM type library or .NET assembly) |
| `msvc-pragma-lib` | C++ | `#pragma comment(lib` |
| `win32-call` | C++ | an identifier followed by `(` from the Win32/COM list (CreateProcessA/W, ShellExecute*, WinExec, CoInitialize(Ex), CoCreateInstance, CoUninitialize, LoadLibrary*, GetProcAddress, FreeLibrary, RegOpenKeyEx*, RegQueryValueEx*, RegGetValue*, CreateToolhelp32Snapshot, Process32First/Next(W), GetExtendedTcpTable, GetExtendedUdpTable, WSAStartup, WaitForSingleObject, CreatePipe, CreateFileA/W, CloseHandle, GetModuleFileNameA/W, OpenProcess, TerminateProcess, MultiByteToWideChar, WideCharToMultiByte, SetConsoleOutputCP, GetStdHandle, SetConsoleMode, GetEnvironmentVariableA/W, SHGetKnownFolderPath, SHGetFolderPathA/W) or the .NET `gcnew` keyword |
| `shell-launch` | C++ | `system`, `_wsystem`, `popen`, `_popen`, `_wpopen`, `_spawn*`, `_wspawn*`, `_exec*`, `_wexec*`, `execv*`, `execl*`, `posix_spawn*`, `fork` followed by `(`, not a member call (`.`/`->` before it) |
| `shell-command` | CMake | an argument (unquoted, quoted or bracket) whose first whitespace-separated word is `powershell`, `pwsh`, `cmd.exe`, `wmic`, `taskkill` or `tasklist` (optionally with `.exe` and a path prefix), or is a one-word argument ending in `.ps1`, `.bat`, `.cmd`, `.vbs` outside the path-data commands (file, if, elseif,
while, string, list, message, cmake_path, get_filename_component, configure_file, install); or `cmd`/`cmd.exe` followed by a `/c` or `/k` argument |
| `win-cmake` | CMake | `include_external_msproject(`, `WINDOWS_REGISTRY`, a `[HKEY_` registry path |
| `win-import-lib` | CMake (tooling build files only: tools/, tests/oracles/, tests/repo_check/, cmake/) | an argument of `target_link_libraries`/`link_libraries` equal (case-insensitive, optional `.lib`) to a Windows system library: kernel32, user32, advapi32, shell32, ole32, oleaut32, uuid, ws2_32, iphlpapi, wininet, winhttp, wbemuuid, comsuppw, psapi, shlwapi, userenv, dbghelp, crypt32, bcrypt, ntdll |
| `shell-script-file` | any | a guarded file with a Windows shell script suffix |

### Lexers

- C++: one pass that keeps line numbers. `//` and `/* */` comments, string literals (with prefixes `L u U u8` and
  escapes), raw strings `R"d(...)d"` and character literals become blanks (a `'` after a digit or letter is a digit
  separator / part of a prefix rule). A `#` that is the first non-blank of a logical line starts a directive; the
  directive text (continued over `\` newlines, comments removed, its own `"header"` kept) is returned separately so
  includes and pragmas are matched on directives only. Code identifiers are matched on the blanked code.
- CMake: one pass producing command invocations `name(args...)` with line numbers; `#` line comments and
  `#[[...]]`/`#[=[...]=]` bracket comments are dropped; quoted arguments keep their content with escapes resolved
  loosely; bracket arguments keep their content. `_WIN32`/`WIN32` conditions are ordinary `if` arguments and match no
  rule.

### Allowlist (in `tooling_portable.cpp`)

| File | Rules | Kind | Reason |
|---|---|---|---|
| `tools/repo_check/checks/offline_probe_os.cpp` | win-header, win32-call | permanent | MG-857: the offline observer must read the OS network-connection and process tables and start the observed program with its handles, which portable C++ cannot do; the Win32 calls are confined to this file and a non-Windows stub reports "observer unavailable" |
| `tools/repo_check/CMakeLists.txt` | win-import-lib | permanent | links iphlpapi and ws2_32 (inside `if(WIN32)`) for offline_probe_os.cpp only |
| `tools/ledger/process.cpp` | shell-launch | permanent | C++20 has no process API; mg_ledger starts git through the C library popen in this one file (MG-837); follow-up candidate |
| `tests/cmake/musicxml_xsd_test.cmake`, `tests/cmake/mcp_musicxml_xsd_test.cmake` | shell-command | temporary (MG-860; removed after MG-860 merged) | still call PowerShell for the MSXML/.NET XSD validator until MG-860 replaces it with the libxml2 validator; present only while those files call PowerShell |
| `tests/cli/CMakeLists.txt`, `tests/mcp/CMakeLists.txt` | shell-command | temporary (MG-860; removed after MG-860 merged) | pass scripts/validate_musicxml.ps1 to the XSD driver until MG-860 replaces it |
| `cmake/owner/` | - | exclusion (out of scope) | owner-only scripts with their own portability check (governance.owner_scripts, MG-865) |
| `scripts/owner/hyperv-clean-vm.ps1` | - | exclusion (out of scope) | the one PowerShell exception: Hyper-V has no portable interface (MG-865) |

A permanent entry whose file is missing or no longer hits any of its rules is a defect (`stale allowlist entry`). A
temporary entry is reported as `resolved` when unused and never fails.

### Output contract

See [contracts/tooling-portable.md](contracts/tooling-portable.md).

### Files

- `tools/repo_check/checks/tooling_portable.cpp` (new; picked up by the checks glob of tools/repo_check/CMakeLists.txt
  or added to its list)
- `tests/repo_check/batches/r6-292.cmake` (new; the two `mg_add_repo_check` registrations, the per-batch pattern of
  tests/repo_check/CMakeLists.txt)
- `tests/repo_check/parity/r6-292.json` (new; required by governance.r6_repo_check_batch_parity for every registration;
  a new check replaces nothing, so `replaces` is empty)
- `tests/governance/CMakeLists.txt` (pointer comment to the batch file, as for the other moved governance tests)
- `.autonomy/evidence/MG-868/portability.md` (evidence)

## Traceability

| Spec item | Named test / case | Evidence |
|---|---|---|
| US1-1 windows.h include in tools/ | governance.r6_tooling_portable_selftest case `win-header-tools` | portability.md (self-test log hash) |
| US1-2 Win32/COM call | self-test cases `win32-call-createprocess`, `win32-call-cocreate` | portability.md |
| US1-3 shell-launching call | self-test cases `shell-launch-system`, `shell-launch-popen`, `shell-launch-wpopen-oracles` | portability.md |
| US1-4 #import / pragma lib | self-test cases `import-directive`, `msvc-pragma-lib` | portability.md |
| US2-1 powershell in a CTest driver | self-test case `shell-command-powershell-driver` | portability.md |
| US2-2 cmd /c, cmd.exe | self-test cases `shell-command-cmd-c`, `shell-command-cmd-exe` | portability.md |
| US2-3 registry / msproject | self-test cases `win-cmake-registry`, `win-cmake-msproject` | portability.md |
| US2-4 import library | self-test case `win-import-lib` | portability.md |
| US2-5 script file | self-test cases `shell-script-file-ps1`, `shell-script-file-bat` | portability.md |
| US3-1 current tree passes | governance.r6_tooling_portable | portability.md (scan log hash) |
| US3-2/3 rule statements and data are not hits | self-test cases `nonhit-comments`, `nonhit-data` | portability.md |
| US3-4 allowlist allowed / other rule | self-test cases `allow-used`, `allow-other-rule` | portability.md |
| US3-5 stale permanent entry; resolved temporary | self-test cases `allow-stale`, `allow-temporary-resolved` | portability.md |
| Edge: out-of-scope files, member calls, `cmd` variable, line numbers, unreadable file | self-test cases `nonhit-scope`, `nonhit-member`, `line-numbers`, `unreadable` | portability.md |

## Assumptions

- Lead decisions (reversible), recorded in spec Assumptions and the allowlist reasons: offline_probe_os.cpp and its
  import libraries; tools/ledger/process.cpp for popen.
- C++ string literals are data: checks such as owner-scripts and threat-model carry the patterns they detect. A real
  call from C++ needs a launching function, which `shell-launch` catches. Recommended over scanning literals, which
  would force allowlisting every check that tests for shell strings.
- `_WIN32` conditionals that choose portable behaviour are allowed (the owner rule forbids Windows APIs and shells,
  not platform-aware standard C++).
- `tests/repo_check/drivers/*.cpp` count as CTest drivers; other C++ test sources under `tests/` are product tests,
  not tooling, and are out of scope.
- Registration lives in a batch file (tests/repo_check/batches/r6-292.cmake) and tests/governance/CMakeLists.txt gets
  a pointer comment, so concurrent features editing the governance list conflict minimally.
- Implementation round 1 (2026-12-05) refined two rules after the first scan of the tree: product test programs under
  tests/ link psapi, advapi32 and user32 (product build, native Windows by the constitution), so win-import-lib covers
  only the tooling's own build files; tests/repo_check/r6-284/lab_bin_driver.cmake reads and tests the env.cmd/env.ps1
  files the lab drop writes, so a script name counts only as a one-word argument outside path-data commands.
- Checks not needed elsewhere: Python and PowerShell files outside the guarded area are MG-869's guard.

## Constitution Check

- I Native Windows toolchain: unchanged; the check is portable C++20 built by the existing presets. PASS
- II Offline, Qt-free core: the check links mg_core (Qt-free JSON) only, opens no connection, starts no process. PASS
- V Test-first: the self-test with planted hits and non-hits is written before the rules. PASS
- VII Provenance, privacy, license: no credentials, no home paths in evidence; MIT unchanged. PASS
- No attribution, no src/ change, no ledger write. PASS

Post-design re-check: PASS (no new dependency, no network, no Qt).

## Project Structure

### Documentation (this feature)

```text
specs/868-mg-868-portability-guard-for-the-tooling/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/tooling-portable.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/tooling_portable.cpp
tests/repo_check/batches/r6-292.cmake
tests/repo_check/parity/r6-292.json
tests/governance/CMakeLists.txt   (pointer comment)
```

**Structure Decision**: one subcommand in the existing mg_repo_check program, registered by its own batch file.

## Known issues

- /speckit-analyze round 1 (2026-12-05): H1 FR-004 whole-file rule vs the `cmake/owner/` directory exclusion (fixed:
  exclusions are scope boundaries, not allowlist entries); M1 spec program list narrower than plan rule shell-command
  (fixed); L1 plan header list wording (fixed). Round 2: 0 CRITICAL, 0 HIGH, 0 MEDIUM.

- Heuristic lexers: a CMake argument built by string concatenation (`set(p "power")` + `"${p}shell"`) is not detected;
  accepted, the guard targets ordinary code, not adversarial obfuscation.
- `tools/ledger/process.cpp` keeps a shell-launching call (popen); making mg_ledger start git without the shell is a
  follow-up for the lead.

## Complexity Tracking

None.
