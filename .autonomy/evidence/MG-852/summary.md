# MG-852 (R6-276) evidence summary: performance report checks in C++

Branch feat/mg-852-checks-performance (slot 5). Build/test logs live in the gitignored out/mg852/ of the slot; their
sha256 is recorded here. No user home path appears in any committed file or in these logs.

## What changed
- 7 scripts ported to `mg_repo_check` subcommands and deleted: perf-baseline, frame-budget, interaction-latency,
  workspace-scale, memory-budget, startup-resume, performance-gate (run, check, --selftest, --manifest, --contaminated).
  Shared header tools/repo_check/checks/perf_report.h. No harnesses existed.
- 16 checker/record tests registered in tests/repo_check/batches/r6-276.cmake (names, pass expressions, 120 s timeouts,
  Qt condition of the memory/startup pairs kept); 6 smoke drivers tests/perf/*_smoke.cmake call
  `<mg_repo_check> <subcommand> --root <src> <report> --smoke`.
- Callers: scripts/run-performance-gate.ps1 and cmake/owner/gpu_console_check.cmake (MG-865 owner script, adapted at
  the merge of main) use mg_repo_check.

## Commands and results
| Step | Command | Exit / result | Log sha256 |
|------|---------|---------------|------------|
| Red planted run (stub rules) | `mg_repo_check <sub> --self-test` | 91 of 118 cases fail as expected | red-planted.log (committed) |
| Green planted run | `mg_repo_check <sub> --self-test` and `--selftest tests/fixtures/perf`, 7 subcommands | 14/14 exit 0 | red-planted.log (committed) |
| Parity | `python -I .autonomy/evidence/MG-852/parity_run.py build/windows-msvc/Release/mg_repo_check.exe` (scripts present) | 132 cases, 0 differ; gate.json/gate.md sha256 equal for 3 runs x 2 modes | parity.md 2a4a272d1ee5920c8d74413a3b4b13d93b4e82fbf24ba61a2afec3b0973a3493 |
| CTest names | `ctest --preset windows-msvc-release -N` before/after | 1329 = 1329, diff empty | names before = after 01981579e27f0e5fa35727c1d9207bcdf5199e2401531c3cb9f6e55f44817a34 |
| Batch tests | 16 checker/record + governance.r6_repo_check_batch_parity + governance.r6_repo_check_helpers | 18/18 passed | 7d7055e08577a34cb581dc78c0fd97863bf7f8aa5a1b2bb433a6d54a4634978f |
| Count check | `ctest -N -R "^(perf\.studio_baseline_checker|perf\.studio_baseline_record|perf\.performance_gate_checker|perf\.performance_gate_record|governance\.r6_repo_check_batch_parity)"` | Total Tests: 5 | - |
| Full Release build after first merge (MG-865/850) | `cmake --build --preset windows-msvc-release -j 8` (below normal) | 0 | 7da41525706777cbe5c2b426f3a62d60bca5cbfe9514e4a2732769724d5646dc |
| Full Release ctest after first merge | `ctest --preset windows-msvc-release -j 8` (below normal) | 1329/1330; governance.r6_premerge_freshness (timing, known flaky) passes alone | 40e2ad33efdc3fe6ce51184a1c62018c858f04aeb3bd679ab960fd99b7482f59 / rerun f2b887ee78256b1e9bbab1a8c49c803df3739ddc2eb70aba72b5689e41351b37 |
| Full Release build after final code merge (MG-849/851) | same | 0 | 965d6f79f6f8d9239eea6b206886dd9319a9ad6aba08f470ccabe47d02999d79 |
| Full Release ctest after final code merge | same | 1329/1330; ux.inventory_drift (QFileDialog entry, unrelated) passes alone | f6ad4953d6e963ab641341b4af17cbeaf96feffe97595468a383b1edad62fcbd / rerun 3b15b19b3d3585c0c7cd6066cf187d2bf899c7e0795696806313a6979ce28dd4 |
| Core release | - | skipped (B6, gate covers) | - |

The last merge of main (d743e2445) brought only the MG-851 record commit (ledger, reports, evidence; no code); after it
`ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` passed 192/192 (log sha256
0ba35039d7ae8dcb04154e96eb7e214292b98b7f3941b735dfa3c2f28c9b16da).
