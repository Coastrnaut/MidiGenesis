# MG-864 (R6-288) parity: PowerShell measurement runners vs CMake runners

Base tree: slot-1 branch `feat/mg-864-perf-timing-campaign-cmake` at 73b171491 (main cc70b92e2 merged), before the
deletion commit, Release build `build/windows-msvc/Release`. Each old runner was run beside its successor on the same
inputs. Run folders were under the slot's gitignored `out/mg864-parity/`; logs, command files and reports are copied
to `parity/` beside this file (sha256 below).

Verdict = runner exit code, number of defect lines, first 16 hex digits of the sha256 of the sorted defect lines joined
with newlines (gate: the `mg_repo_check performance-gate check` ERROR lines; timing and campaign: one line per report
field that differs from `tests/repo_check/r6-288/expected-fields.json` after removing the documented dropped
host-sampling fields). The PowerShell runners had no CTest registration and no planted fixtures, so the cases are
the runs below. Recorded in `tests/repo_check/parity/r6-288.json` (checked by `governance.r6_repo_check_batch_parity`).

| Case | Inputs | Old (PowerShell) | New (CMake) |
|---|---|---|---|
| current-tree | gate on a build folder of `mg_perf_standin` copies named after the six manifest benchmarks, writing the recorded baseline reports | exit 0; check `performance_gate: OK metrics=60 regressions=0`; 0 defects (e3b0c44298fc1c14) | exit 0; same check line; 0 defects (e3b0c44298fc1c14); gate.json and gate.md byte-identical after removing the run folder name |
| missing-executable | gate on a build folder with only mg_repo_check | exit 2; 6 `-> missing executable`; run exit 1, check exit 1; 1 defect `ERROR host metadata missing` (9dcd5cbe75e0e2e9) | exit 2; same lines; 1 defect `ERROR host metadata missing` (9dcd5cbe75e0e2e9) |
| timing-fixture | build timing, preset windows-msvc, the 8 default steps, on a copy of `tests/repo_check/r6-288/timing-project` | exit 0; 8 steps exit 0; report fields = expected + step fields `cl_max, cpu_load_max, cpu_load_mean, host_after, host_before, msbuild_max, samples` (the dropped list): 0 defects | exit 0; 8 steps exit 0, same step order; fields = expected: 0 defects |
| campaign-fixture | `tests/fixtures/campaign_small.json` with max-jobs 1, then resume | exit 0 / 0; summary fields = expected + `averageCpuPercentOfMachineOverWall, cpuPercentOfMachineSamples, gpuMemUsedMiBSamples, gpuName, gpuUtilPercentSamples, nvidiaSmiAvailable, peakWorkingSetMiBSampled, processCpuSecondsAtExit, sampleIntervalMs` (the dropped list): 0 defects | exit 0 / 0; fields = expected: 0 defects; campaignReport status/stopReason/jobsCompleted/jobsTotal/jobsRunThisSession/resumed equal to the old run in both phases (interrupted/max_jobs/1/4/1/false, complete/complete/4/4/3/true) |

Intended value differences (not verdicts): timing `priority` is `inherited` (was `belownormal`); `binary_dir` is
written with forward slashes; the old runner wrote UTF-8 with a byte-order mark, the new one without; durations are
printed with one decimal (`0.4 s` where the old one printed `0 s`); gate `commands.txt` lists the reports in the order
CMake's JSON reader returns the manifest keys (alphabetical) instead of manifest order; refusals exit 2 (the old
scripts threw, exit 1).

## Defect fixed by the port (real Release build)

`ONLY=studio`, quick mode, real `build/windows-msvc/Release`:

- old: `studio_baseline ... -> missing executable`, run exit 1, check exit 1, runner exit 2. The benchmarks are
  programs inside the consolidated test runners (`mg_studio_tests studio_baseline ...`), so the PowerShell runner,
  which looks for `studio_baseline.exe`, measured nothing on the current tree.
- new: `studio_baseline ... -> exit 0 in 8.4 s` (started as `mg_studio_tests studio_baseline`, offscreen), run exit 1
  (54 metrics not run because of ONLY), check exit 0 (`performance_gate: OK metrics=60 regressions=0`), runner exit 1.

## CTest name list

`ctest-names-before.txt` (1330 names, before the feature's CMake changes) and `ctest-names-after.txt`; the diff is in
`ctest-names-diff.txt` (expected: only `+governance.r6_perf_runner_cmake`).

## Files

- `84c5384b1514ae9c146594f749f625bdb1041dcb8cdf704b3788dcf39f0ea467  parity/new-camp1.log`
- `0514ace45f6fc1687587af0a75817e8e7b0f464c4749b2d5a7af9dfac0c131b9  parity/new-camp2.log`
- `88347a908dc6c897dde71cf3dfe1166e6bb788a0c93592d0a2d541d337e57e0c  parity/new-ct-commands.txt`
- `95f4b3290690c249284e903b6b845945e2901c4398a4167db3a852bcec3d8b7d  parity/new-ct.log`
- `2dbd1f3ff2e88cb19e384cf2a9b530dbe9267f395494a67457406a85afc164e0  parity/new-me-commands.txt`
- `fedb87298ca59b2664c269b4af69644b1e07dc26a13f6241ef3a3e2a29b5f733  parity/new-me.log`
- `5ef39bc22e53a6a1dfef3330f23e639dad9ecac1977bc6f5e408166541761a2e  parity/new-phase1-summary.json`
- `4a706abf13448a94b171a23eb314a60957546c5fa86f260f1aa010b02ee74725  parity/new-phase2-summary.json`
- `e2d8d180bdbea2c8557e46c40360154f019a01437800fed641c79b7ad3450e2f  parity/new-real-commands.txt`
- `e2fcb7ab2d029fec27350dd9cb9488adbd613cad6f9d28215c7fb333ae8cc5fb  parity/new-real.log`
- `6b10b25320c8c8a7a303cd3e23b9f4bf35f9c8cc49284b9d8b0e1fa449a3e928  parity/new-timing-fx.json`
- `30af38d13cf3ce4300b89bd81fe24fd6a0c77e36e3c124ca5cd8ba8909bdfbd3  parity/new-timing.log`
- `f4fee6ad0bcb279ed707cd756e693c8f2e9caef3b11c5f5ab243134e32392dca  parity/old-camp1.log`
- `fb01f79e27f43e064a349de581d6d94ec8c282b2065233b12e0dfcd0b70c5491  parity/old-camp2.log`
- `8e8f799e0700c2e3daf6600037efb850d0e90635aeb7b1f0a6c9168ab355865e  parity/old-ct-commands.txt`
- `d21a10352bde7507deed231d34d84b59443a9b60cbcf1acf2bafc63d5abebc11  parity/old-ct.log`
- `cc7c2c6f574e2f94e28396e1f4ef2264f138dc840e20708d2d6202838a0eea1e  parity/old-me-commands.txt`
- `a28fb0a3a006d62d6b4a4392d8d9915f1d3f39f68626d17d1a39e36d342ec028  parity/old-me.log`
- `ca958d495e7157695a40d648c5056e97538a360d387f0df947257836447e2976  parity/old-phase1-summary.json`
- `29377df946a8eb0c0bcfbcfe6c508a3134432fa8ec9cf7b7f6e4ac1f9cecf52a  parity/old-phase2-summary.json`
- `28efea8beb77a3694c746f1d51b77d6a120d2d8eda101d4f9f3a149a1b26c4c1  parity/old-real-commands.txt`
- `0f85b1a53827c5295bfe31b8641c5c8e9570ad5af82ba1716e1a1ae0792f9c10  parity/old-real.log`
- `dfc17ae37f1bfc45a9eaf428afe3ec3b23e6ad5d8dc6a414f81ac640a7ad4878  parity/old-timing-fx.json`
- `7cf7235370708ad3c6cb864a1629941ef7156ffd12f2bd3e542516d9a221c684  parity/old-timing.log`
- `318aea666f52c96ca8ed325cf90f82eb529bf0af127863ca3d8d9b242f175fbb  ctest-names-before.txt`
- `a21a1a2e351b31771b154fd4f9e2e2df63e26d8063819ab671a530049a32fe03  ctest-names-after.txt`
- `bba7fc3b146898dc4de5986ffa33c966cd182242b669fae9ced30247501e4af1  ctest-names-diff.txt`
