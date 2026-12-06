# Feature Specification: E46 performance scaling census

**Feature Branch**: `feat/mg-772-816-experiment-prebuild`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-802 (R6-157), theme T26 (Performance scaling census); kind experiment; cost offline. Runs the
preregistered entry E46 (docs/lab/round6/experiments-r6.md#e46, entry sha256
`4d83efef7191cf173b5f47f859ebd60df4c38e339799936569cbe622f86c013b`) unchanged. Informs paper reason C20-R4 (manuscript
limitation 13); moves no claim reason (evidence weight census, no family).

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI and a planted root
holding the real E46 entry, run with the slot's Release binaries on the smallest grid; dry runs, never of record). The
registered run on the R6-230 evidence build, started outside ctest, and its result
docs/lab/engineering/rounds/round6/results/E-46/result.md remain the only open task.

## Clarifications

### Session 2026-12-06

- Q: On which host is E46 timed? → A: The engineering machine; its metadata (CPU, logical processors, RAM, OS; no user
  or machine name) is recorded and results are per host.
- Q: Is load controlled or checked before timing? → A: No (lead decision F3): Windows has no load average and the
  parallel-slot regime never gives an idle machine, so E46 is descriptive single-process timing; the logical processor
  count is recorded, no run is refused or repeated because of load, and the result labels every timing as taken
  without load control.
- Q: Which build is timed? → A: The R6-230 evidence build (source commit, preset, compiler full version and flags);
  the runner refuses another source commit as `not_run: wrong_build`; the binary sha256 is recorded as information
  only; Debug is never timed.
- Q: Does the registered run happen inside ctest? → A: No. `research.r6_e46` runs only the runner self-check and the
  dry run; the registered run is started with `python -I scripts/experiments/run_experiment.py E46` outside ctest, so
  parallel test jobs never share the timed process window.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; the mock arm is a pipeline check only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Time the frozen grid and describe the scaling (Priority: P1)

The agent runs E46 through the preregistered runner. The studio benchmark times every stage (engines, MGL compile,
analysis of all metrics, critic, SMF export, MusicXML export and the full song pipeline) over bars
{8, 16, 32, 64, 128, 256, 512} x tracks {1, 2, 4, 8, 16} with 2 warm-ups and 30 measured iterations, then repeats the
whole census once on the same host. The research lead reads per-stage and full-pipeline log-log slopes of median wall
time against note count, each with its range over the two censuses, labelled as taken without load control on the
stated host and build.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e46`.

**Acceptance Scenarios**:

1. **Given** two complete censuses with every stage timed in every cell, **When** the analysis runs, **Then** the
   primary is the full-pipeline log-log slope (least squares over the 35 cell medians) with its range over the two
   censuses, every stage has a slope, and the outcome is `support` (descriptive result reported).
2. **Given** a census in which a stage is missing from the timing report or reported failed, **When** the analysis runs,
   **Then** the run is void: the outcome is `not_estimable` with the missing stage named.
3. **Given** a build whose catalog has no `bench run`, **When** E46 runs, **Then** the outcome is `not_estimable` with
   the reason and a coverage table.
4. **Given** every timing, **When** the result is written, **Then** it is labelled "taken without load control" and
   carries the host's logical processor count, CPU and the build label.

### User Story 2 - Secondary figures and the repeat noise figure (Priority: P2)

The research lead reads per-stage slopes, stage shares of total time, the repeat-census ratio of medians per cell and
which secondaries the build cannot measure.

**Independent Test**: `research.r6_e46`.

**Acceptance Scenarios**:

1. **Given** two censuses, **When** the analysis runs, **Then** each cell and stage has a repeat ratio of medians and
   the stage shares of total time sum to 1 per census.
2. **Given** a stage whose slope exceeds 1.0 in both censuses, **When** the analysis runs, **Then** it is listed
   descriptively as a stage whose slope looks superlinear (input for the entry's paper branch: a bug is filed, no claim
   moves) and the outcome stays `support` (the registered analysis makes no comparison with a threshold).
3. **Given** a secondary the build cannot measure (per-cell peak memory, 160 bars x 8 tracks, the default metric set vs
   `--all` ablation, the R6-004 realism points), **When** the analysis runs, **Then** it is reported `not_estimable`
   with its reason and never changes the outcome.

### Edge Cases

- A crash (recorded exit code) or a timeout of a census invocation is a pre-declared technical failure: excluded,
  counted and listed; the census is then incomplete and the outcome is `not_estimable`.
- A cell median of 0 ms cannot enter a log-log fit: the cell is listed and left out of that stage's slope.
- The build source commit is not the R6-230 evidence build: the runner refuses (`not_run: wrong_build`), never the
  analysis.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E46 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through the
  studio CLI command `studio bench run` with JSON output, in the release configuration only.
- **FR-002**: Grid: bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16} (35 cells), 2 warm-ups and 30 measured
  iterations per timing, seed from the 20261203 family; two complete censuses (the second is the same-host repeat).
- **FR-003**: Primary: log-log slope of full-pipeline median wall time against note count (least squares over the 35
  cell medians), reported with its range (minimum and maximum) over the two censuses. No test, no interval, no p.
- **FR-004**: Secondaries: per-stage slopes with ranges; peak working set and its slope where measurable; time and
  memory at 160 bars x 8 tracks; stage share of total time per census (each of the five component stages' summed
  medians over the sum of the five; the pipeline, which contains them, is reported as its own total); repeat-census
  ratio of medians (census 2 over census 1) per cell and stage, summarised per stage by median, minimum and maximum;
  the default metric set vs `--all` ablation; engine timings.
- **FR-003a**: Slope: least squares of ln(median ms) on ln(notes) over the cells of one census; a cell with a median or
  note count of 0 is left out of that fit and listed.
- **FR-002a**: Each census invocation has a time limit of 24 hours; a timeout is a pre-declared technical failure.
- **FR-005**: Outcome: `not_estimable` (void) when a census invocation is not observed (crash or timeout), the report
  outcome is not `ok` or lists failed stages, any of the 35 frozen cells is absent, any of the six per-cell stages is
  absent or not ok in a cell, or the catalog lacks `bench run`; `support` otherwise (descriptive: slopes and timings
  reported for the stated host and build). `contrary` and `null` are not used: the registered analysis makes no
  comparison with a threshold; stages whose slope exceeds 1.0 in both censuses are only listed (secondary
  `slope_above_1`). `not_run` (a runner refusal, for example a wrong build) is a blocker.
- **FR-006**: Every result is labelled as single-process timings taken without load control, with the host CPU,
  logical processor count, RAM, OS and the build label (compiler, preset, fp mode, engine version, source commit). No
  run is refused or repeated because of load; Debug is never timed; the binary sha256 is information only.
- **FR-007**: The registered run is never started inside ctest (it is started with
  `python -I scripts/experiments/run_experiment.py E46`); `research.r6_e46` runs the analysis on a simulated CLI
  and a dry run on the smallest grid only.
- **FR-008**: Only pre-declared technical failures are excluded; each is counted and listed. Exit codes follow the
  R6-061 table only; the verdict is in result.outcome.
- **FR-009**: Offline only: no provider, no network, 0 USD; evidence holds no credentials, user or machine name or
  home-directory path.
- **FR-010**: Evidence: result.md, cells.tsv (census, cell, stage, median, notes) and the two raw bench reports under
  docs/lab/engineering/rounds/round6/results/E-46/.

### Key Entities

- **Cell**: bars, tracks, notes, per-stage timing (median, p95, samples, ok).
- **Census**: one bench report (grid, warm-ups, iterations, seed, build, host, load note, cells, engines, peak working
  set).
- **Slope**: stage, slope per census, range, cells used, cells left out.
- **E46 result**: outcome, primary, secondaries, labels, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every one of the 35 cells x 6 per-cell stages appears in both censuses or the run is reported void.
- **SC-002**: 100% of planted missing stages end `not_estimable`; 100% of planted superlinear stages are listed under
  `slope_above_1` while the outcome stays `support`.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e46` passes.

## Assumptions

- `studio bench run` times six per-cell stages (mgl_compile, analyze_all, critic, export_smf, export_musicxml,
  pipeline) plus engine timings; the entry's seven stages are these six plus the engine timings (lead decision,
  reversible).
- The bench has no per-cell selection: one invocation of the full grid times all 35 cells in one process (the entry
  asks one process invocation per cell; reported as a preregistration mismatch).
- The bench reports peak working set once per invocation, has no 160-bar cell, no default-metric-set stage and takes no
  song, so per-cell peak memory, the 160 x 8 point, the metric-set ablation and the R6-004 realism points are
  `not_estimable` with their reasons (preregistration mismatches).
- "Looks superlinear" is read as a least-squares slope above 1.0 in both censuses; it is listed only and never decides
  the outcome (lead decision, reversible).
- E46 reads no recorded LLM data; no provider arm exists.
- No product change: mg_core stays Qt-free.
