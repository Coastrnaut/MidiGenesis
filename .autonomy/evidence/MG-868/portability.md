# MG-868 (R6-292) portability guard for the tooling: evidence

Revision: 2b8a8c5581e16e122ad6a7202fa19304556f1d0f (branch feat/mg-868-tooling-portability-guard, main merged at
73a2ec02b). Build: windows-msvc-release (MSVC, -j 8, below normal). Core-release: skipped (B6, the gate covers it).
All paths below are repository-relative; no credentials, no user home paths.

## Commands, exit codes and logs

| Command | Exit | Log | sha256 |
|---|---|---|---|
| `ctest --preset windows-msvc-release -N -R "^(governance\.r6_tooling_portable\|governance\.r6_tooling_portable_selftest)"` (Total Tests: 2) | 0 | count-check.log | 30265e7bc64bbc20f5448af7b090ff1e50f9656d8dd34996635c13c12dcf5eaa |
| `ctest --preset windows-msvc-release -R "^(governance\.r6_tooling_portable\|governance\.r6_tooling_portable_selftest\|governance\.r6_repo_check_batch_parity)" -j 8` (3/3 passed) | 0 | named-tests.log | 5208343598e30bb05bb64cf69b9d9570df0b63321b9e8e32d4c2d915289277dc |
| `mg_repo_check tooling-portable --files <git ls-files list>` (`tooling portable: OK (479 files, 49 allowlisted hits)`) | 0 | scan.log | 711d482f37e32e75641b38de57531665f7b2e19c9b0dd56d17e4dd02b34d0f64 |
| `mg_repo_check tooling-portable --self-test` (`tooling-portable self-test: OK (40 cases)`) | 0 | selftest.log | 7a9cacfd2b57d22ee89bc29e286ed059f5e53367a1d930164aed5b73e5a70d80 |
| `ctest --preset windows-msvc-release -j 8` full Release suite after the final merge of main (1333/1333 passed, 709 s) | 0 | out/mg868-ctest-full.log (not committed, gitignored) | 6c082fa6730d62436459bdeca3cc090ae4613f4442e7e29c8a6351eb263a603d |

The first full run (before the second merge of main) failed governance.r6_install_without_python (empty fixture folders
missing; fixed on main by chore 73a2ec02b, merged here) and governance.r6_premerge_freshness (load timeout; passed alone
in 38 s). Neither touches this feature's files.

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
| tests/cmake/musicxml_xsd_test.cmake, tests/cmake/mcp_musicxml_xsd_test.cmake | shell-command | temporary (MG-860) | PowerShell MSXML/.NET XSD validator until MG-860 |
| tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt | shell-command | temporary (MG-860) | pass scripts/validate_musicxml.ps1 to that driver until MG-860 |

Scope exclusions (never scanned): cmake/owner/ (owner-only, governance.owner_scripts, MG-865);
scripts/owner/hyperv-clean-vm.ps1 (Hyper-V, MG-865).

## Current-tree hits and dispositions

| File | Rule | Disposition |
|---|---|---|
| tools/repo_check/checks/offline_probe_os.cpp (5 headers, 37 calls) | win-header, win32-call | allowlisted (lead decision) |
| tools/repo_check/CMakeLists.txt:22 | win-import-lib | allowlisted |
| tools/ledger/process.cpp:87,89,166,168 | shell-launch | allowlisted (lead decision); follow-up: start git without the shell or move git calls out |
| tests/cmake/*musicxml_xsd_test.cmake, tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt | shell-command | temporary until MG-860 (entries become RESOLVED, then removable) |
| tests/performance.cmake, tests/regression/CMakeLists.txt (psapi), tests/fault_storage.cmake (advapi32), tests/qt_headless.cmake (user32) | - | product test programs, outside win-import-lib scope (not tooling) |
| tests/repo_check/r6-284/lab_bin_driver.cmake (env.cmd, env.ps1) | - | path data read/tested, not a command |

No new hit came from the features merged meanwhile (MG-856, MG-858, MG-859 and the r6-281 chore): the scan on the merged
tree passes with the same 49 allowlisted hits.
