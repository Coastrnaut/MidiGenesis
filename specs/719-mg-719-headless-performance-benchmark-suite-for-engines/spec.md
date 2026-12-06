# Feature Specification: Headless performance benchmark suite for engines, analysis and the song pipeline

**Feature Branch**: `feat/mg-674-755-checks-and-bench`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-719 (R6-151), preamble S1. Headless performance benchmark suite for engines, analysis and the song pipeline. Why: theme T26 (Performance scaling census); enables the experiments of theme T26. Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: engine, analysis and pipeline cost is measurable from the shipped CLI with repeated, invocation-aware timings (answers manuscript limitation 13, no systems measurements). Basis: Georges et al. 2007, doi:10.1145/1297027.1297033; Kalibera & Jones 2013, doi:10.1145/2464157.2464160. Acceptance scenarios: Smoke run on the small grid corner produces a schema-valid report with every stage, host metadata and invocation-level medians; a Debug build is labelled, never compared silently; no personal path in the report. Failure that must be detectable: A stage is missing from the report, a single-iteration timing is reported as a result, or host metadata is absent."

**Ledger scope**: Ship `midigenesis_ws studio bench run` (studio envelope, JSON out, R6-061 exit-code table: a completed benchmark exits 0 with `result.outcome` ok | stage_failed and the failed stage named; bad input exits 2 or 5): times each registered engine, MGL compile, analyze-all (every registered metric), the independent critic, SMF and MusicXML export and the offline full-song pipeline (brief, offline plan, compose, analyze, export) on deterministic synthetic songs over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16}; per cell 2 warm-up and 10 measured iterations in each of 3 process invocations; reports median, p95, bootstrap CI of the median, note count, peak working set and host metadata without personal paths; no load figure, never refuses on load. Acceptance: `ctest --preset windows-msvc-release -R "^(cli\.r6_bench_smoke|governance\.r6_bench_report_schema)"` passes. Predecessors MG-644, MG-659, MG-667, MG-662, MG-651, MG-652 (all pass).

## Clarifications

### Session 2026-12-05

- Q: How many invocations and iterations, and are they configurable? → A: 3 process invocations x 10 measured iterations after 2 warm-ups by default; warm-ups and iterations are params and are recorded in the report (FR-002, FR-006).
- Q: How is peak memory measured? → A: The process's peak working set through the Windows process API, read in the command handler only (FR-004, FR-009).
- Q: Are GUI or piano-roll timings in scope? → A: No; headless stages only (GUI timings belong to the studio's own performance work).
- Q: Where are timings taken? → A: A monotonic (steady) clock in the command around core calls; the core is not instrumented (FR-009).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Benchmark the stages from the shipped CLI (Priority: P1)

An experiment runner runs `midigenesis_ws studio bench run --params {...} --json` on a grid (the small `smoke` corner or the `full` census grid) and gets one report: for every grid cell (bars x tracks) and every stage, the median, p95 and a bootstrap confidence interval of the median over the measured iterations, the note count of the synthetic song, the peak working set and the host and build metadata.

**Why this priority**: manuscript limitation 13 (no systems measurements); the T26 experiments need a shipped, repeatable instrument.

**Independent Test**: `cli.r6_bench_smoke`.

**Acceptance Scenarios**:

1. **Given** the smoke grid (bars {8,16} x tracks {1,2}), **When** the bench runs, **Then** the report lists every stage (engines, mgl_compile, analyze_all, critic, export_smf, export_musicxml, pipeline) for every cell with median, p95, CI and sample count, the engine table lists every registered engine, and `result.outcome` is `ok` (exit 0).
2. **Given** a stage that fails on a cell, **When** the bench completes, **Then** it exits 0 with `result.outcome` `stage_failed` and the failed stages named (a failure is reported, not hidden).
3. **Given** an unknown grid name or an iteration count out of range, **When** the bench is asked to run, **Then** it exits 2 (usage) with a studio error code; a merge file that is not a bench report of the same grid exits 5 (validation).
4. **Given** measured iterations below 2, **When** asked, **Then** the request is refused (exit 2): a single-iteration timing is never reported as a result.

---

### User Story 2 - Invocation-level medians (Priority: P1)

Variance arises between process runs (Kalibera & Jones), so the default is 3 process invocations x 10 measured iterations with 2 warm-ups. Each invocation is one run of the command; a later run merges the reports of the earlier ones (`merge`: their files) and reports, per cell and stage, the median of the invocation medians with their minimum and maximum, and the number of invocations.

**Why this priority**: per-iteration medians of one process understate the variance.

**Independent Test**: `cli.r6_bench_smoke` (three invocations, the third merging the first two).

**Acceptance Scenarios**:

1. **Given** two earlier smoke reports written with `--out`, **When** a third run merges them, **Then** its report has `invocations` = 3 and a `summary` per cell and stage with the median of the three invocation medians, min and max.
2. **Given** a merge report from a different grid, iteration counts or build, **When** merged, **Then** the run is refused with exit 5 naming the mismatch.

---

### User Story 3 - Honest labelling and privacy (Priority: P1)

The report names the build (compiler full version, build type, source commit, preset of the build tree, floating-point mode) and the host (CPU, logical processors, RAM, OS). A Debug (or other non-Release) build is labelled `comparable: false` with a warning, never compared silently. No path, user name or machine name appears. Windows has no load average: the report records no load figure and says so; the bench never refuses to run on load.

**Why this priority**: timings without their build and host are not evidence.

**Independent Test**: `governance.r6_bench_report_schema` (the committed smoke report and the schema) and `cli.r6_bench_smoke` (live report).

**Acceptance Scenarios**:

1. **Given** the committed `tests/r6/bench/smoke-report.json`, **When** checked, **Then** it validates against the bench report schema (`mg.bench.v1`), carries host and build metadata, and contains no path, drive letter, user folder or machine name.
2. **Given** a report whose build type is Debug, **When** checked, **Then** `comparable` must be false and a warning present (schema rule, checked on a doctored copy).
3. **Given** a report missing a stage or host metadata, or with a single measured iteration (doctored copies), **When** checked, **Then** the check fails naming the defect.

### Edge Cases

- A stage that cannot run on a cell (for example an empty song) is reported with `ok: false` and its error code; the cell's other stages still run.
- Very large cells (512 bars x 16 tracks) are part of the `full` grid only; the smoke grid stays small enough for the test suite.
- The engine stage is per engine on the engine catalogue's fixed fixture input (not per cell): one row per registered engine.
- Timings are wall-clock (steady clock) around core calls; nothing in the core is instrumented.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio bench run` MUST be a registered studio command (catalog record, closed params schema, read-only unless `--out`, no song needed) on both studio hosts.
- **FR-002**: Params: `grid` (`smoke` | `full`, default `smoke`), `warmup` (0..10, default 2), `iterations` (2..100, default 10), `merge` (up to 9 earlier report files), `out` (report file), `overwrite`.
- **FR-003**: For every cell of the grid the bench MUST build a deterministic synthetic song (seed 20261203; sections of 8 bars, a 4-chord loop, tracks cycling over a fixed engine list) and time the stages mgl_compile (MGL text to song), analyze_all (every registered metric), critic (the independent critic), export_smf (standard MIDI file bytes), export_musicxml (MusicXML text) and pipeline (brief, offline plan, compose, analyze, both exports); the engines stage times every registered engine on its catalogue fixture input.
- **FR-004**: Every timing MUST be reported as median, p95 (nearest rank), bootstrap 95% CI of the median (1000 resamples, seeded) and sample count over the measured iterations (>= 2), after the warm-ups; the note count of the cell's song and the peak working set of the process MUST be reported.
- **FR-005**: The report MUST carry host metadata (CPU name, logical processors, RAM bytes, OS name and build), build metadata (compiler full version, build type, source commit, preset of the build tree, fp mode, engine version), `comparable` (true only for Release) and a load note saying no load figure is recorded; it MUST contain no path, user or machine name.
- **FR-006**: Merging earlier invocation reports MUST check grid, iteration counts and build identity, and report invocation-level summaries (median of invocation medians, min, max, invocation count).
- **FR-007**: Outcome and exit codes MUST follow the studio exit table: completed run exit 0 with `result.outcome` ok | stage_failed and `failed_stages`; usage errors exit 2; an unreadable merge file exits 3; merge validation errors exit 5; an output file problem exits 3 (missing folder) or 7 (exists, or inside a project).
- **FR-008**: The report schema MUST be published (`docs/lab/engineering/rounds/round6/bench/schema.md` and a JSON Schema file beside it) and a committed smoke report `tests/r6/bench/smoke-report.json` MUST validate against it.
- **FR-009**: mg_core stays unchanged and Qt-free; the handler is Qt-free; the peak working set is read through the Windows process API in the handler only; offline, no provider, no process launches.

### Key Entities

- **Bench report** (`mg.bench.v1`): grid, iteration counts, invocation index, host, build, cells (bars, tracks, notes, stages), engines, peak working set, invocations and summary, outcome.
- **Stage timing**: ok, median_ms, p95_ms, ci_low_ms, ci_high_ms, samples, error (when not ok).
- **Invocation summary**: per cell and stage the median of invocation medians, min, max, count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The smoke run reports all 7 stages for all 4 cells and every registered engine, exit 0, outcome ok.
- **SC-002**: The merged third invocation reports invocations = 3 and a summary for every cell and stage.
- **SC-003**: The committed smoke report validates; each doctored defect (missing stage, missing host metadata, one iteration, Debug labelled comparable) is detected.
- **SC-004**: No report contains a path or user name (checked by pattern).
- **SC-005**: The two named tests pass; neither asserts a timing bound (timings are reported, not gated).

## Assumptions

- `studio run --script` batching (MG-697) is not shipped yet; the bench is batchable through it once it lands (no change needed here).
- Report validation and invocation merging are in C++ (the handler and the governance check), not Python, following the owner's C++-first rule; `scripts/experiments/` may later read the reports.
- The R6-004 realism sets are not used by the smoke test (synthetic songs only); they can be benchmarked later through the same command with an input option.
- Evidence: the two test logs under `.autonomy/evidence/MG-719/`; offline, 0 USD.
