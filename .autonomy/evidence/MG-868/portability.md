# MG-868 (R6-292) portability guard for the tooling: evidence

Revision: the final-merge commit of branch feat/mg-868-tooling-portability-guard (main merged at 421c35272, record
MG-864; code last merged at 3f99a8a48 with MG-860 and MG-864). Build: windows-msvc-release (MSVC, -j 8, below normal).
Core-release: skipped (B6, the gate covers it). All paths below are repository-relative; no credentials, no user home
paths.

## Commands, exit codes and logs

| Command | Exit | Log | sha256 |
|---|---|---|---|
| `ctest --preset windows-msvc-release -N -R "^(governance\.r6_tooling_portable\|governance\.r6_tooling_portable_selftest)"` (Total Tests: 2) | 0 | count-check.log | d3a0c27b4ec47ca07d778a1884caf4dd4761083cefd1589fa910aa65f4538bb0 |
| `ctest --preset windows-msvc-release -R "^(governance\.r6_tooling_portable\|governance\.r6_tooling_portable_selftest\|governance\.r6_repo_check_batch_parity)" -j 8` (3/3 passed) | 0 | named-tests.log | 781a25cc693ed6406de55f0eeae9a393deb27908cffdfcfc709afaf6e15b61ac |
| `mg_repo_check tooling-portable --files <git ls-files list>` (`tooling portable: OK (490 files, 42 allowlisted hits)`) | 0 | scan.log | 7cfd6d214e27ca17c1435024199727f6788762cf37d0fb746d98a5ad73aff5c9 |
| `mg_repo_check tooling-portable --self-test` (`tooling-portable self-test: OK (40 cases)`) | 0 | selftest.log | 7a9cacfd2b57d22ee89bc29e286ed059f5e53367a1d930164aed5b73e5a70d80 |
| `ctest --preset windows-msvc-release -j 8` full Release suite on fe9417e91 (main 3f99a8a48 merged): 1333/1334, only governance.gate_evidence failed | 8 | out/mg868-ctest-full.log (gitignored) | 54d5e7aca3d18bc385cd8d63713492221ad287b93f88720d3ef11af0aadf6928 |
| `ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8` after merging the MG-864 record (421c35272): 196/197, only governance.gate_evidence failed | 8 | (console) | - |

governance.gate_evidence fails on main itself, independent of this feature: it reads the latest recorded gate manifest
(MG-860 gate AJ, then MG-864 gate AK) and refuses the skipped export.musicxml_xsd and mcp.export_musicxml_xsd lines
(MG-860 made them skip with exit 77 when no MSVC libxml2 is installed). Earlier full runs on this branch also showed
load-only failures that passed alone: governance.r6_premerge_freshness (38 s alone), core.project_large_import (6.6 s
alone); governance.r6_install_without_python failed until the r6-281 fixture chore (73a2ec02b) was merged. A run on
2b8a8c558 (main 73a2ec02b) passed 1333/1333.

Scan time on the repository: about 0.7 s wall clock (SC-004 bound 5 s).

## Rules and planted cases

9 rules (win-header, import-directive, msvc-pragma-lib, win32-call, shell-launch, shell-command, win-cmake,
win-import-lib, shell-script-file), each with at least one planted hit (26 hit cases, including `#include <windows.h>`
in tools/ and `execute_process(COMMAND powershell ...)` in a CTest driver), plus non-hit cases (rule comments, string
data, manifest keys, a `cmd` variable, `_WIN32`/`WIN32` conditionals, out-of-scope files, member calls), line numbers,
allowlist behaviour (allowed, other rule, stale, stale missing file, temporary resolved), unreadable file (exit 2), the
real allowlist's form and one end-to-end run on files on disk: 40 cases.

## Allowlist (tools/repo_check/checks/tooling_portable.cpp)

| File | Rules | Kind | Reason |
|---|---|---|---|
| tools/repo_check/checks/offline_probe_os.cpp | win-header, win32-call | permanent | MG-857: the offline observer reads the OS connection and process tables and starts the observed program; Win32 confined to this file, non-Windows stub reports "observer unavailable" |
| tools/repo_check/CMakeLists.txt | win-import-lib | permanent | links iphlpapi and ws2_32 (inside if(WIN32)) for offline_probe_os.cpp only |
| tools/ledger/process.cpp | shell-launch | permanent | C++20 has no process API; mg_ledger starts git through popen in this one file (MG-837) |
| (removed) tests/cmake/musicxml_xsd_test.cmake, tests/cmake/mcp_musicxml_xsd_test.cmake, tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt | shell-command | temporary (MG-860) | reported RESOLVED once MG-860 merged, then removed |

Scope exclusions (never scanned): cmake/owner/ (owner-only, governance.owner_scripts, MG-865);
scripts/owner/hyperv-clean-vm.ps1 (Hyper-V, MG-865).

## Current-tree hits and dispositions

| File | Rule | Disposition |
|---|---|---|
| tools/repo_check/checks/offline_probe_os.cpp (5 headers, 37 calls) | win-header, win32-call | allowlisted (lead decision) |
| tools/repo_check/CMakeLists.txt:22 | win-import-lib | allowlisted |
| tools/ledger/process.cpp:87,89,166,168 | shell-launch | allowlisted (lead decision); follow-up: start git without the shell or move git calls out |
| tests/cmake/*musicxml_xsd_test.cmake, tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt | shell-command | gone after MG-860 merged (validate_musicxml.ps1 deleted); temporary entries removed |
| tests/performance.cmake, tests/regression/CMakeLists.txt (psapi), tests/fault_storage.cmake (advapi32), tests/qt_headless.cmake (user32) | - | product test programs, outside win-import-lib scope (not tooling) |
| tests/repo_check/r6-284/lab_bin_driver.cmake (env.cmd, env.ps1) | - | path data read/tested, not a command |

No new hit came from the features merged meanwhile (MG-856, MG-858, MG-859, MG-860, MG-864 and the r6-281 chore,
including the new tools/musicxml_xsd validator and the cmake -P performance scripts): the scan on the merged tree passes
with 42 allowlisted hits, all in the three permanent entries.
