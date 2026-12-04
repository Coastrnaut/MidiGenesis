# Research notes: MG-542 Performance baseline

Sources: S750, S751 (new); conventions reused from MG-289 (`profile_tool`) and MG-430 (`roll::summarize`).
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S750 PROCESS_MEMORY_COUNTERS_EX | Peak working set and peak commit charge (private bytes) are lifetime peaks of a process | One child process per journey makes the peaks attributable to that journey | In-process deltas; heap hooks; ETW | `perf.studio_baseline_smoke`, `perf.studio_baseline_record` |
| S751 GetSystemTimes | Idle, kernel (including idle) and user ticks summed over processors | Busy fraction before/after a run exposes a loaded host | PDH counters; no record | `perf.studio_baseline_checker` |

Design notes (project decisions):

- Six journeys, each in its own child process: paint, edit, save, open, generate, playback (definitions in
  specs/542-mg-542-performance-baseline/plan.md). Every repetition must reproduce the same output hash; a journey
  that does not fails instead of reporting a time.
- Nearest-rank percentiles, the same definition as MG-289 and MG-430.
- The report (`mg.studio.baseline.v1`) carries CPU, logical processors, physical memory, OS and kernel, compiler,
  Qt, build configuration, platform plugin, source revision, UTC time and host load; `scripts/perf_baseline_check.py`
  refuses a Debug report as a baseline.

## Recorded baseline

Raw reports and the comparison: `.autonomy/evidence/MG-542/baseline-run1.json`, `baseline-run2.json`,
`comparison.md`. Host: Intel Core i9-14900K, 32 logical processors, 63.7 GiB, Windows 11 (kernel 10.0.26300),
MSVC 19.51, Qt 6.11.1, Release, windows platform plugin, 30 repetitions after 3 warm-ups per journey. Both runs were
taken while other builds used the machine (CPU load 0.96/1.00 and 0.58/0.43 before/after): **loaded host**, not
idle-host numbers.

| Journey | p50 run 1 / run 2 (ms) | p95 run 1 / run 2 (ms) | peak working set (MiB) |
|---|---|---|---|
| paint (roll render, 7,000 notes) | 8.07 / 14.03 | 11.10 / 19.37 | 43 |
| edit (apply + repaint) | 88.9 / 82.1 | 190.7 / 229.4 | 55 |
| save (durable commit) | 6.14 / 4.53 | 15.71 / 5.50 | 39 |
| open (attach workspace) | 107.1 / 64.1 | 642.4 / 72.4 | 37 |
| generate (full preset song) | 12.3 / 11.9 | 18.2 / 13.2 | 29 |
| playback (1 s of audio) | 20.5 / 9.15 | 37.2 / 10.3 | 23 |

The run-to-run spread under load reaches 74% (paint p50) and 9x (open p95); a later comparison should use an idle
host and treat differences of this size as noise. Every repetition of a journey produced the same output hash and the
two runs produced the same hashes.

## Limits

- This host only; no designated reference host exists (owner-pending). The host is shared with concurrent builds;
  the load columns say how busy it was.
- "Paint" is `QWidget::render` into an image (the widget's real paint path), not display latency.
- The playback journey measures rendering one second of audio offline, not audio device latency or glitches.
- The baseline asserts nothing about the AutoCreator section 7 design targets; MG-544/MG-545 compare against them.
