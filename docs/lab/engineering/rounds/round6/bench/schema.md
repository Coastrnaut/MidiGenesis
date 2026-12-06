# Benchmark report `mg.bench.v1` (MG-719, R6-151)

Produced by `midigenesis_ws studio bench run` (also `midigenesis_studio_core`); contract:
`specs/719-mg-719-headless-performance-benchmark-suite-for-engines/contracts/bench.md`. Machine-readable schema:
[bench-report.schema.json](bench-report.schema.json) (draft 2020-12 subset of the MCP schema checker). A committed smoke
report, `tests/r6/bench/smoke-report.json`, is validated by `governance.r6_bench_report_schema`.

## What is measured

Per grid cell (bars x tracks; `smoke` bars 8,16 x tracks 1,2; `full` bars 8..512 x tracks 1..16) a deterministic
synthetic song is built (sections of 8 bars, the loop C Am F G, tracks cycling over bass_octave, comp_block, arp_up,
pad_voice_led, contour_arch). The stages, timed with a steady clock around the core calls:

| stage | times |
|---|---|
| `mgl_compile` | MGL text to song (parse and compile) |
| `analyze_all` | every registered metric (the metric registry report) |
| `critic` | the independent critic with default options |
| `export_smf` | standard MIDI file bytes |
| `export_musicxml` | MusicXML text |
| `pipeline` | brief, offline plan, compose, analyze, both exports (length from the cell's bars; instrumentation from the preset) |

`engines` times every registered engine on its catalogue fixture input (one row per engine, not per cell).

## Statistics

Each timing runs `warmup` untimed and `iterations` (>= 2) measured times: `median_ms`, `p95_ms` (nearest rank),
`ci_low_ms`/`ci_high_ms` (2.5th and 97.5th percentiles of 1000 bootstrap medians, seeded 20261203) and `samples`.
A single iteration is never reported as a result. Variance between process runs is shown by running the command
several times (default 3) and passing the earlier reports in `merge`; the last run's `summary` gives per cell and stage
(and per engine) the median of the invocation medians with min, max and the invocation count.

## Labelling and privacy

`build` names compiler, build type, the build tree's preset folder name, fp mode, engine version and source commit;
`comparable` is true only for Release (otherwise a warning says so). `host` gives CPU name, logical processors, RAM and
OS build. No path, user or machine name is written. `load.recorded` is always false: Windows has no load average, and
the bench never refuses to run on load. Timings are measurements, not gates: no test asserts a timing bound.

## Rules checked beyond the schema

Every ok timing has samples >= 2 and equals the report's `iterations`; every cell has all six stages; a build type
other than Release has `comparable` false and a warning; no string contains a drive letter path, a backslash, `/Users/`
or `/home/`.
