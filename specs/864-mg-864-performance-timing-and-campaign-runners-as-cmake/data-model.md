# Data model (MG-864)

## Gate run folder `<OUT>/run-<UTC stamp>[-quick]/`

| File | Content |
|---|---|
| `revision.txt` | short commit, `+working-tree` when tracked files are dirty |
| `commands.txt` | header `# MG-551 performance gate <name>, revision <rev>, build <build>, mode quick|full`, one line per report key (`... -> exit <c> in <s> s`, `-> TIMEOUT after <n> s (killed after <s> s); its metrics are not measured`, `-> missing executable`, `<key> skipped (ONLY)`), last line `performance_gate run -> exit <a>; check -> exit <b>` |
| `<file>` / `<file>.partial` | benchmark report (manifest `file`); `.partial` after a timeout |
| `<key>.log`, `<key>.log.err` | benchmark stdout / stderr |
| `gate.json`, `gate.md` | written by `mg_repo_check performance-gate run` (unchanged format) |

## Timing report `<OUT_DIR>/<LABEL>.json`

Fields (order kept): `label, preset, configuration, target, configure_args, jobs, priority, source_revision,
source_dirty, binary_dir, logical_processors, vs_projects, autogen_projects, compiler_cache_status, steps`.
Step fields: `step, command, exit_code, started_utc, seconds, log`.
Dropped (host sampling): step `host_before, host_after, samples, cpu_load_mean, cpu_load_max, cl_max, msbuild_max`.
Changed value: `priority` is `inherited` (was `belownormal`, set by the script itself). `exit_code` is an integer, or
the text CMake reports for a stopped program.

## Campaign summary `<OUT_DIR>/<LABEL>-summary.json`

Fields: `schema` (`midigenesis.campaign-measurement`), `label, startedUtc, command, exitCode,
wallSecondsMeasuredByScript, logicalProcessors, campaignReport, notes`. `campaignReport` keeps `status, stopReason,
jobsCompleted, jobsTotal, jobsRunThisSession, resumed, session, totals` or is null.
Dropped (host sampling): `processCpuSecondsAtExit, averageCpuPercentOfMachineOverWall, sampleIntervalMs,
cpuPercentOfMachineSamples, peakWorkingSetMiBSampled, nvidiaSmiAvailable, gpuName, gpuUtilPercentSamples,
gpuMemUsedMiBSamples` and the `<label>-samples.csv` file.

## Recorded field lists `tests/repo_check/r6-288/expected-fields.json`

`{"timing": [...], "timing_step": [...], "campaign": [...], "campaign_report": [...]}`: the lists above; the test
compares key lists exactly (order-insensitive).

## Parity record `tests/repo_check/parity/r6-288.json`

Batch record format of tests/repo_check/parity (MG-836): one check `performance-gate`, tests
`[governance.r6_perf_runner_cmake]`, `replaces` the three PowerShell runners, cases `current-tree`,
`missing-executable`, `timing-fixture`, `campaign-fixture` with `old`/`new` = `{exit, defects, defects_digest}`.
