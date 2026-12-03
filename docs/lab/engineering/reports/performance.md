# Performance and memory

All numbers below were measured on one machine with `bench_tool` (tests/tools/bench_tool.cpp).
Raw JSON is in `.autonomy/evidence/MG-124/` and `.autonomy/evidence/MG-075/`. Nothing here is
estimated or extrapolated. Results on other hardware will differ.

## Machine

| Item | Value |
|---|---|
| CPU | Intel Core i9-14900K |
| RAM | 64 GB |
| Disk | Samsung SSD 9100 PRO 4 TB (NVMe) |
| GPU | NVIDIA RTX A6000 (not used: every engine runs on the CPU) |
| OS | Windows 11 Pro 10.0.26300 x64 |
| Build | MSVC 19.51 Release (`/O2`), Qt 6.11.1 |

## Reference song pipeline (MG-124)

Command: `bench_tool pipeline 30 <dir>`. Each of the 30 runs composes the 160-bar
progressive-trance reference song (128 BPM, D minor; about 5 minutes of music, 6,963 notes) with a
different seed. It then analyses the song, renders a 44.1 kHz stereo WAV, exports the full
production bundle, and re-reads the exported MIDI. Times are wall clock per run.

| Stage | p50 | p95 | max |
|---|---|---|---|
| Compose (algorithmic, single thread) | 7.4 ms | 18.1 ms | 19.4 ms |
| Analysis (39 metrics + composite score) | 20.9 ms | 48.7 ms | 52.3 ms |
| WAV render (original oscillator synth) | 1.55 s | 3.40 s | 5.18 s |
| Full bundle export (MIDI, per-track, variations, WAV, MusicXML, JSON, hashes) | 1.69 s | 3.75 s | 3.76 s |
| MIDI re-read of the exported file | 1.3 ms | 2.4 ms | 4.9 ms |

**Memory:** the process peak working set was 272 MiB over the 30 runs. The working set at the
end was 15 MiB, against 12.7 MiB at start.

**Load during this run:** three other compilers were building the project at the same time.
The p95 and max values therefore include contention. The p50 values are the representative
figures.

## Earlier measurements (MG-075)

- Composing the reference song alone, Release, 50 runs: p50 8.63 ms, p95 9.06 ms. This run had no
  concurrent load.
- Worker-protocol round trip against the **mock** worker: p50 53.7 µs. This is IPC overhead only
  and says nothing about model inference speed. No real model is approved or installed.

## Not measured

- Neural or LLM inference latency: no model is approved, so there is nothing real to measure.
- Studio frame times on very large projects, and memory under long editing sessions.
- Other CPUs, GPUs and laptops.

## Reproduce

```powershell
cmake --build --preset windows-msvc-release
$env:PATH = "C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"
build\windows-msvc\Release\mg_qt_tests.exe bench_tool pipeline 30 $env:TEMP\mg-bench
build\windows-msvc\Release\mg_qt_tests.exe bench_tool compose 50
```

## Core workload profile and budgets (MG-289)

Tool: `profile_tool` (`tests/tools/profile_tool.cpp`, Qt-free, links `mg_core` only plus Windows `psapi`).
Baseline: `docs/lab/engineering/benchmarks/perf-baseline-v1.json` (Release, measured 2026-11-30 on the machine in the table above:
Intel Core i9-14900K, 32 logical processors, 64 GB, Windows 11 Pro build 26300, MSVC 19.51 (`_MSC_FULL_VER`
195136260)). Raw check outputs are in `.autonomy/evidence/MG-289/measurements/`.

**Method.** Each workload runs in its own child process: warm-up runs (not counted), then timed repetitions with a
steady clock. Every repetition must produce the same output hash, or the measurement is rejected. Percentiles use the
nearest rank: p-th = sorted[ceil(p x n) - 1]. Peak memory is the child's peak working set and peak private bytes, so
it includes the fixed start-up footprint, which is reported separately as `idle`. Throughput = notes / p50.
Baseline: 3 warm-ups + 30 repetitions per workload (10 repetitions if a probe run exceeds 1 s).

**Load during the baseline:** 54 compiler, link, MSBuild and ctest processes from other agents were running. p95 and
max include that contention; p50 is the representative figure. Results on other hardware will differ.

| Workload | Notes | p50 | p95 | Peak WS | Notes/s at p50 |
|---|---|---|---|---|---|
| `compose_reference` (160-bar reference song) | 6,970 | 9.28 ms | 9.87 ms | 7.5 MiB | 750,722 |
| `compose_short` (24-bar synthwave) | 1,037 | 0.93 ms | 1.00 ms | 6.0 MiB | 1,113,976 |
| `mgl_compile_reference` (parse + compile) | 325 | 0.58 ms | 0.66 ms | 6.3 MiB | 563,845 |
| `mgl_compile_corpus_song` (five-minute song) | 7,311 | 14.94 ms | 26.44 ms | 10.0 MiB | 489,357 |
| `metrics_baseline_reference` (39 metrics) | 6,970 | 21.76 ms | 23.87 ms | 6.6 MiB | 320,340 |
| `metrics_registry_reference` (all registered metrics incl. audio preview) | 6,970 | 1,913 ms | 1,955 ms | 85.1 MiB | 3,643 |
| `evolve_small` (population 4, 2 generations) | 1,024 | 5.13 ms | 5.43 ms | 7.1 MiB | 199,715 |
| `midi_roundtrip_reference` (export + parse + import) | 6,970 | 3.32 ms | 3.61 ms | 7.9 MiB | 2,102,057 |
| `regression_library_hand_cases` (16 MG-288 cases, all metrics) | 1,112 | 898 ms | 920 ms | 14.4 MiB | 1,238 |
| `idle` (start-up footprint) | 0 | - | - | 4.4 MiB | - |

**Cost:** 0 provider calls, 0 tokens, 0 money (measured: every workload is offline `mg_core` code and the profiler
links no network code).

**Budgets.** Statistic: the median, because it is robust to the occasional slow repetition on a shared machine.
- *Ceiling tier (default gate, CTest `perf.ceiling`, all presets):* 1 warm-up + 3 repetitions. p50 <= M x baseline
  p50 + 2 s, with M = 100 for optimized builds and M = 1000 for Debug. Peak working set <= 4 x baseline + 512 MiB.
  The measured Debug/Release p50 ratio is at most 25.7 (`debug-release-ratio.txt`), so the Debug ceiling leaves about
  39x headroom for load. This tier catches order-of-magnitude regressions and hangs, not small slow-downs.
- *Tight tier (opt-in, Release only):* 2 warm-ups + 15 repetitions. p50 <= 1.5 x baseline + 5 ms, p95 <= 2.5 x
  baseline p95 + 10 ms, peak working set <= 1.5 x baseline + 32 MiB. Enable it with
  `cmake --preset windows-msvc -DMIDIGENESIS_PERF_BUDGETS=ON`, then `ctest --preset windows-msvc-release -L perf`. On an
  unoptimized build the tool refuses this tier (exit 2) and never reports a pass. It passed on the baseline machine
  (`check-tight-release.txt`).
- The `idle` workload has a memory budget only.

**Not measured (no number is given):**
- Provider orchestration (Claude or a compatible HTTPS provider, MCP tool loop). It is not part of `mg_core` and
  needs explicit opt-in, credentials and spend approval. No real-model run was performed.
- Optional local inference on the NVIDIA RTX A6000. No local model is approved or installed, and every profiled engine
  runs on the CPU.

**Reproduce / new baseline (never overwrites):**

```powershell
cmake --build --preset windows-msvc-release --target profile_tool
build\windows-msvc\Release\mg_core_tests.exe profile_tool check . --tier ceiling
build\windows-msvc\Release\mg_core_tests.exe profile_tool baseline . --out docs\lab\engineering\benchmarks\perf-baseline-v2.json --revision <sha> --load-note "<load>"
```
