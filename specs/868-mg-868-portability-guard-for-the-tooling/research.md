# Research: Portability guard for the tooling (MG-868, R6-292)

## R1 What counts as a call in C++
- Decision: Win32/COM API identifiers followed by `(` in code (comments and literals blanked), Windows headers in
  `#include` directives, `#import`/`#using`, `#pragma comment(lib`, and shell-launching C library functions.
- Rationale: these are the constructs the owner rule names (windows.h, COM, .NET, Win32 calls, cmd/powershell). Shell
  words inside string literals are inert unless passed to a launching function, which is itself a hit.
- Alternatives: scanning string literals for `powershell`/`cmd /c` (rejected: owner-scripts and threat-model checks
  carry those strings as detection data and planted cases; they would need allowlisting, defeating "minimal");
  flagging every `_WIN32` conditional (rejected: 15 portable uses emulate platform path/case/newline behaviour).

## R2 What counts as a call in CMake
- Decision: tokenise invocations; a program word (`powershell`, `pwsh`, `cmd.exe`, `wmic`, `taskkill`, `tasklist`, or a
  `.ps1/.bat/.cmd/.vbs` script) as the first word of any argument, or `cmd` followed by `/c`/`/k`; registry and
  `include_external_msproject` as Windows-only commands; Windows system libraries in `target_link_libraries`.
- Rationale: matches `execute_process(COMMAND powershell ...)`, `add_test(... COMMAND cmd /c ...)`, `set(PS pwsh)`,
  `find_program(X NAMES powershell)`, while ignoring rule comments, `GATE_ENV_POWERSHELL`, the manifest key strings
  `"\"powershell\": ..."` and `"powershell=not used ..."` and a variable named `cmd`.
- Alternatives: a plain substring grep (rejected: 20+ comment and manifest-key false positives in the current tree).

## R3 Current tree survey (main 7132b439e)
| File | Rule | Disposition |
|---|---|---|
| tools/repo_check/checks/offline_probe_os.cpp | win-header, win32-call | allowlist (lead decision, MG-857) |
| tools/repo_check/CMakeLists.txt | win-import-lib | allowlist (links for offline_probe_os.cpp) |
| tools/ledger/process.cpp | shell-launch (`_popen`, `_wpopen`, `popen`) | allowlist (lead decision); follow-up candidate |
| tests/cmake/musicxml_xsd_test.cmake, tests/cmake/mcp_musicxml_xsd_test.cmake | shell-command (powershell) | temporary allowlist until MG-860 |
| `_WIN32` conditionals in tools/ledger and tools/repo_check (15) | none | portable behaviour choice |
| comments "no cmd or powershell" (about 20) | none | rule statements |
| tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt | shell-command (`-DSCRIPT=.../validate_musicxml.ps1`) | temporary allowlist until MG-860 |
| tests/performance.cmake, tests/regression/CMakeLists.txt (psapi), tests/fault_storage.cmake (advapi32), tests/qt_headless.cmake (user32) | none (product test programs, not tooling build) | out of win-import-lib scope |
| tests/repo_check/r6-284/lab_bin_driver.cmake (env.cmd, env.ps1 read and tested) | none (path data) | not a command |

## R4 Registration
- Decision: tests/repo_check/batches/r6-292.cmake with `mg_add_repo_check`, a parity record with empty `replaces`,
  pointer comment in tests/governance/CMakeLists.txt.
- Rationale: governance.r6_repo_check_batch_parity requires a record per registered test; the per-batch file pattern
  avoids shared-file conflicts with concurrent features.
