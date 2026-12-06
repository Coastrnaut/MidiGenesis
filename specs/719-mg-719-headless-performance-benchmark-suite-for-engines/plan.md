# Implementation Plan: Headless performance benchmark suite for engines, analysis and the song pipeline

**Branch**: `feat/mg-674-755-checks-and-bench` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/719-mg-719-headless-performance-benchmark-suite-for-engines/spec.md` (MG-719, R6-151)

## Summary

A new studio command `bench run` (mg_studio_cli, Qt-free, both hosts) builds a deterministic synthetic song per grid
cell, times six song stages plus every registered engine with a steady clock around the existing mg_core calls,
summarises each timing (median, nearest-rank p95, seeded bootstrap CI of the median, sample count), records the peak
working set, host and build metadata without paths, and merges earlier invocation reports into invocation-level
summaries. A C++ governance check validates the committed smoke report against the published schema and catches
doctored defects; a CLI test runs the smoke grid three times and merges. No timing is asserted.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core: mgl (compileMgl / plan compile), analysis (registryReport), orchestration
(independent critic), midi (compositionToSmf, writeSmf), export (toMusicXml), generators (GeneratorRegistry, composeSong),
shell (simpleRequest), core (build provenance, json, sha256); Windows API in the handler only (research R3):
`__cpuid` brand string, `GetActiveProcessorCount`, `GlobalMemoryStatusEx`, `RtlGetVersion` (ntdll via
GetProcAddress) and `K32GetProcessMemoryInfo`.

**Storage**: report JSON written only with `--out` (Invocation::writeOutput: refuses inside a project and existing files)

**Testing**: CTest `cli.r6_bench_smoke` (midigenesis_ws, RUN_SERIAL, LABELS bench) and
`governance.r6_bench_report_schema` (mg_core_tests program, deterministic)

**Target Platform**: Windows x64

**Project Type**: CLI command + test tools

**Performance Goals**: the smoke grid (4 cells, small iteration counts in the test) finishes in well under a minute;
the full grid is for experiment runs, not the suite

**Constraints**: Qt-free; offline; no process launches; mg_core unchanged; mg_studio_cli links only mg_core and
mg_mcp (configure-time check) plus kernel32 system calls; no timing assertions; no path, user or machine name in output

**Scale/Scope**: 7 bar values x 5 track values (35 cells) in `full`, 4 cells in `smoke`; 7 stages; about 40 engines

## Constitution Check

- I toolchain (C++/CMake, MSVC, no pin) PASS; II offline, deterministic inputs (seeded synthetic songs, seeded
  bootstrap), timings are measurements and kept as such PASS; III engines untouched (only called) PASS; IV locks
  untouched (no song writes) PASS; V test-first: two named tests registered before the command PASS; VI honest claims:
  no single-iteration result, Debug labelled not comparable, load not measured and said so PASS; VII provenance/MIT:
  synthetic songs only PASS. Post-design re-check: PASS.

## Design

Contract: [contracts/bench.md](contracts/bench.md). Data model: [data-model.md](data-model.md). Research: [research.md](research.md).

- `src/cli/studio_bench.cpp`: `addBenchCommand(Registry&)` (declared in studio_core.h, called from addBuiltinCommands);
  row `bench run`, songOptional, writes nothing to the workspace, exit codes {0,1,2,3,5,7}; catalog record with a closed
  params schema (grid, warmup, iterations, merge, out, overwrite) and output schema; examples: an unknown grid (exit 2)
  and a merge file that does not exist (exit 3), so the catalog sufficiency test stays fast.
- Synthetic song per cell: MGL text built in the handler (`MGL 1`, tempo 120, 4/4, C major, sections of 8 bars named
  S1..Sn, a 4-chord HARMONY loop C Am F G, T tracks cycling over bass_octave, comp_block, arp_up, pad_voice_led,
  contour_arch with fixed roles), compiled once outside the timed loop for the other stages; the note count is that
  song's.
- Stages: `mgl_compile` (text to composition), `analyze_all` (analysis::registryReport), `critic` (orch::critique with
  default options), `export_smf` (compositionToSmf + writeSmf to bytes), `export_musicxml` (toMusicXml to a string),
  `pipeline` (shell::simpleRequest of a fixed brief with the cell's bars and tracks, gen::composeSong, registryReport,
  SMF and MusicXML bytes). `engines`: each GeneratorRegistry::builtin() engine on catalogFixtureInput with the catalog
  fixture seed. A stage that throws or returns an error gets ok false with its error code; other stages still run.
- Statistics: samples in milliseconds (double); median; nearest-rank p95; bootstrap CI: 1000 resamples with a
  RandomStream seeded 20261203, percentile 2.5/97.5 of resample medians.
- Metadata: host {cpu (brand string via __cpuid), logical_processors, ram_bytes (GlobalMemoryStatusEx), os ("Windows"
  + build number from the kernel32 file version or `RtlGetNtVersionNumbers`; see research R3)}; build from
  mg::thisBuild() plus `preset` from a compile definition MG_BUILD_PRESET (the build tree's directory name: Release,
  Debug..., never a path); `comparable` = build type Release; Debug adds a warning. `load`: {"recorded": false,
  "note": "..."}.
- Merge: read each file (<= 4 MiB), parse, check schema id, grid, warmup, iterations and build identity
  (compiler, build type, source commit); a mismatch is `studio.validation.bench_merge` (exit 5), an unreadable file
  `studio.io.bench_merge` (exit 3). Summary per cell/stage and per engine: median of the invocation medians, min, max,
  count; invocation index = merged + 1.
- `governance.r6_bench_report_schema`: C++ program `r6_bench_report_schema_check` in mg_core_tests reading the
  committed `tests/r6/bench/smoke-report.json` and the published JSON Schema
  `docs/lab/engineering/rounds/round6/bench/bench-report.schema.json`, validated with the repository's schema subset
  checker where it is reachable from mg_core tests, else with an explicit structural check in the program (research R4),
  plus semantic rules: all 7 stages per cell, host fields present, samples >= 2, Debug implies comparable false and a
  warning, no path pattern (drive letter, backslash, `/Users/`, `/home/`); each doctored copy must fail.
- `cli.r6_bench_smoke`: C++ test program in tests/cli (pattern of the other cli tests) that runs `midigenesis_ws studio
  bench run --params {"grid":"smoke","warmup":1,"iterations":3} --out <tmp>/inv1.json --json` twice, then a third run
  with merge of the two files; checks exit 0, outcome ok, every stage per cell, engine table, host metadata,
  invocations 3 and a summary per cell/stage, no path; also exit 2 for iterations 1 and for an unknown grid, exit 5 for a
  merge of a report of another grid. RUN_SERIAL, LABELS "bench", TIMEOUT 900.

## Assumptions

- The test uses 1 warm-up and 3 iterations to keep the suite short; defaults stay 2 and 10 (recorded in the report).
- Evidence: the two test logs under `.autonomy/evidence/MG-719/`. Agents build Release only (B6).

## Known issues

- K1: agents build Release only and never the core preset (B6); mg_studio_cli's link rule is checked at configure time.
- K2 (reversible lead decision): the prompt suggests Python aggregation of invocations; following the owner's C++-first
  rule the merge is in the command itself (`merge` param), and the schema check is a C++ program, not Python.
- K3 (reversible lead decision): `studio run --script` (MG-697) is not shipped; the three invocations are three
  command runs; batching comes free once MG-697 lands.
- K4: analyze-all uses analysis::registryReport (every registered metric) because the `analyze --all` command (MG-691)
  is not shipped; the stage is the same computation.

## Project Structure

```text
src/cli/studio_bench.cpp, src/cli/studio_core.h, src/cli/studio_commands.cpp, src/CMakeLists.txt (MG_BUILD_PRESET)
tests/r6/bench/{bench_report_schema_check.cpp, bench_smoke_check.cpp, smoke-report.json}
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt
docs/lab/engineering/rounds/round6/bench/{schema.md, bench-report.schema.json}
docs/lab/reference/cli/command-catalog.md (regenerated)
```

- Analyze 2026-12-05: 0 CRITICAL/HIGH; FR-001 T004/T005, FR-002 T005, FR-003 T004, FR-004 T004/T007, FR-005 T007,
  FR-006 T006, FR-007 T004/T006, FR-008 T002/T008, FR-009 T004/T007; SC-001..SC-005 covered by T003/T008/T010.
- Implement note 2026-12-05: smoke run (1 warm-up, 3 iterations) of 4 cells and 292 engines takes about 4 s per
  invocation in Release; the committed report is a default run (2 warm-ups, 10 iterations). Catalog examples are the
  early refusals (existing output 7, missing output folder 3, positional words 2) because the catalog forbids JSON
  braces in example arguments and the examples must stay fast; the output file is therefore checked before timing.
- K5 (implement): the pipeline stage's instrumentation comes from the planner preset (the brief has no track count), so
  it varies with bars only; its length is 2 s per bar clamped to the planner's 60..1200 s.
