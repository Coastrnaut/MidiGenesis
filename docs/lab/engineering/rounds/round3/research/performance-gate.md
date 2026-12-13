# Research notes: MG-551 Performance gate

Sources: S755 (Microsoft, acquiring high-resolution time stamps; reused from MG-544/545), S756 (Nielsen, response-time
limits; reused from MG-545/550) and S751 (GetSystemTimes, host load; reused from MG-542/550). No new source IDs: the
range allocated to this branch was used up after the ID collision noted in the MG-547 section of
[measured-results.md](../performance/measured-results.md). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S755 time stamps | QueryPerformanceCounter is the steady, high-resolution clock for intervals; timer resolution and scheduling bound what short intervals mean | compare p95 with an absolute allowance (+5 ms) on top of the relative one, so sub-millisecond rows do not flag timer noise | relative only (flags 0.5 ms -> 0.9 ms) | `perf.performance_gate_checker` (doubled p95 flagged, baseline not) |
| S756 response limits | about 0.1 s feels instantaneous; about 1 s keeps the flow | the 100 ms input-feedback target is reported per row "on this host"; no new target is introduced | a single pass/fail gate number | recorded gate run |
| S751 GetSystemTimes | busy/idle time over all processors | every report carries load before/after; comparisons on a loaded host are labelled, not suppressed | skipping loaded runs (would hide data) | `perf.performance_gate_record` |

## What was built

- `docs/lab/engineering/rounds/round3/performance/gate-manifest.json`: 60 gated metrics from six benchmark reports (MG-542 studio journeys,
  MG-544 frame budget on both render paths, MG-545 interaction latency after the drag-release fix, MG-546 workspace
  scale, MG-548 memory budgets, MG-550 startup/resume); each with its selector, unit, kind (time or memory), baseline
  read from the recorded report and, where section 7 sets one, its target (16.7 and 33 ms for raster frames, 100 ms for
  input feedback). The manifest also lists what is not gated (MG-543, MG-547, MG-549, with reasons) and the blockers.
- `cmake -P cmake/perf_gate.cmake` (MG-864; options `QUICK`, `OUT`, `ONLY`, `BUILD`, `MANIFEST`, `QT_BIN`, `STAMP`):
  runs every benchmark with the recorded arguments (or `-DQUICK=ON`, labelled) from the Release build into a new
  `run-<UTC>` folder (never reused), on the manifest's Qt platform (offscreen except the frame budget, whose widget is
  never mapped on the desktop), stops a benchmark after its timeout, records commands, exit codes, durations and the
  source revision, then evaluates. Benchmarks that live in the consolidated test runners are started as
  `<runner> <benchmark>`. The 2026-12-01 runs below were made with the earlier PowerShell runner.
- `mg_repo_check performance-gate` (MG-852, formerly a Python script): `run` extracts the metrics and writes
  `gate.json` + `gate.md`; `check` refuses a summary without host metadata, with a missing metric, with a target result
  that disagrees with the value, with a regression flag that disagrees with the rule or is not listed, without
  blockers, or with a personal path; `--selftest` runs the fixtures and the rule itself.
- Rule: time regresses above baseline x 1.5 + 5 ms; memory above baseline x 1.25 + 16 MiB; a different CPU (or a
  recorded, different processor count or memory size) is "different host" and never a regression; load above 0.5 labels
  the comparison "loaded host"; a run whose platform, OpenGL renderer, session or autosave settings differ from the baseline report is "different settings" and a report measured under another benchmark's load can be labelled "contaminated" (`--contaminated`); neither is compared. A row whose own status is failed is "not measured" with its error.

## Recorded gate run

Two runs on this host (`docs/lab/engineering/rounds/round3/performance/gate.md`, `.autonomy/evidence/MG-551/run-*`):

- run-20261201T175404Z, full: 60 metrics, no regressions, none missing; frame and interaction labelled contaminated by another agent's concurrent frame_budget_bench (reported, not compared); studio rows on the offscreen platform are 'different settings'.
- run-20261201T183644Z, frame and interaction alone: 30 metrics measured, 30 not run; renderer changed to the hardware GPU since the baseline, so frame rows are 'different settings'.
- Targets on this host: song160 raster frames meet 16.7 ms; notes100k raster scroll (18.7 ms) and overlay (32.4 ms) miss 16.7 ms and meet 33 ms, zoom (35.7 ms) misses both; notes1m misses both; input feedback meets 100 ms except notes1m commit (558 ms).
- Not counted but worth a quiet-host re-measurement: studio open p95 1.30 s (p50 216 ms) against a 72 ms windows-platform baseline.
- An earlier run (run-20261201T173942Z) was stopped: the frame bench's visible window showed '(Not Responding)' on the owner's Remote Desktop during 6 s notes1m frames; since then the measured widget is never mapped (Qt::WA_DontShowOnScreen), other benchmarks run offscreen, and every benchmark has a timeout (STOPPED.md).

## Limits

- One host, not a designated reference host; the accelerated path here is software OpenGL in a remote session.
- Baselines and the gate run were measured while other agents were building; spreads of 2x between runs of the same
  benchmark were observed (MG-542 run1/run2, MG-550 first/second run), which is why the allowance is wide; a quiet host
  would allow a tighter rule.
- The gate does not run in CI (tens of minutes); CTest checks the rules and the recorded summary only.
