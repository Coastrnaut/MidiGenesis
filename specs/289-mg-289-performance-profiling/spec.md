# Feature Specification: MG-289 Performance profiling

**Feature Branch**: `worktree-agent-abe3da7f7b44b00c3` (spec directory `289-mg-289-performance-profiling`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-289 Performance profiling: Profile new generation, MGL, metric and orchestration workloads on native MSVC and optional A6000 local inference. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Measured p50/p95, memory and costs, no extrapolated claims. Use existing MidiGenesis code and preserve historical gates. Lead direction: deterministic, repeatable profiling (wall time with warm-up and repetitions, peak memory where measurable on Windows, note throughput) for core paths, with stored baselines and budgets that tolerate machine noise (state the statistic and thresholds); CTest entries must not be flaky - tight budgets behind an opt-in, generous ceilings in the default gate (up to 8 agents gate concurrently). Record the machine/configuration of each baseline; never claim performance on unmeasured machines."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Genuine blockers (recorded, not worked around): provider orchestration needs an opted-in provider, credentials and spend approval; A6000 local inference needs an approved installed model. Both are reported as not measured.

- Q: Which statistic do budgets use, and why? → A: The median (p50) for time with p95 as a secondary tight-tier check; the median is robust to the occasional slow repetition caused by concurrent builds. Peak memory uses the single per-process peak (it is a maximum, not a sample statistic).
- Q: How many warm-ups and repetitions? → A: Baseline: 3 warm-ups, 30 repetitions per workload (2 warm-ups, 10 repetitions for workloads whose median exceeds 1 s in Release). Default gate ceiling check: 1 warm-up, 3 repetitions. Tight tier: 2 warm-ups, 15 repetitions.
- Q: How is per-workload peak memory isolated? → A: The profiler re-launches itself once per workload (`run <workload>` child), so the process peak working set and peak private bytes belong to that workload alone (plus the executable's fixed start-up footprint, which is also measured and reported as the `idle` workload).
- Q: How is the tight tier enabled? → A: CMake option `MIDIGENESIS_PERF_BUDGETS=ON` (default OFF) registers `perf.budget_tight` with CTest label `perf`, for the Release configuration only; the tool also refuses the tight tier itself unless built with optimization (NDEBUG), exiting 2 without a pass.
- Q: Where is the baseline and what does "cost" mean? → A: `docs/benchmarks/perf-baseline-v1.json` (Release build, this development machine). Cost = provider calls, input/output tokens and money spent by the run; the profiled paths are offline, so each is a measured 0 (the tool links no network code). GPU, model and provider costs are not measured.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measured profile of core workloads (Priority: P1)

A maintainer wants one repeatable command that measures the main offline workloads (song generation, MGL
compilation, the metric registry, evolution, and MIDI export/import). For each workload it reports wall-time
p50 and p95 over a fixed number of repetitions after warm-up runs, the peak memory of a process that runs only
that workload, the number of notes produced or processed and the note throughput. It also reports the external
cost (provider calls, tokens, money) of the run.

**Why this priority**: The acceptance is "measured p50/p95, memory and costs, no extrapolated claims"; nothing
else in the feature is meaningful without a measurement procedure.

**Independent Test**: run the profiler for one workload with a small repetition count; the report lists p50,
p95, min, max, repetitions, warm-ups, peak memory, notes and throughput, and every repetition produced the same
output hash.

**Acceptance Scenarios**:

1. **Given** a workload and a repetition count, **When** profiled, **Then** warm-up runs are excluded from the statistics and p50/p95 use the stated nearest-rank definition.
2. **Given** a deterministic workload, **When** it is repeated, **Then** every repetition yields an identical output hash, and a differing hash fails the run (profiling a non-deterministic path is an error, not a measurement).
3. **Given** any run, **Then** the external cost is reported as measured zero calls, zero tokens and zero money, because the profiled paths make no provider or network calls.

---

### User Story 2 - Stored baselines with recorded machine (Priority: P1)

A maintainer wants the measured numbers stored as a versioned baseline that records the machine (CPU model,
logical processors, memory, OS build), compiler and build configuration, date, source revision, repetitions and
any known load during measurement. A baseline is never overwritten; new hardware or a new build gets a new
baseline. Documentation quotes only numbers that appear in a stored baseline.

**Independent Test**: the baseline file contains a machine block and the per-workload statistics; writing a
baseline to an existing path is refused.

**Acceptance Scenarios**:

1. **Given** a measurement, **When** stored as a baseline, **Then** the file names the machine, compiler, configuration, revision, date, repetitions, warm-ups and a load note.
2. **Given** an existing baseline file, **When** a new baseline is written to the same path, **Then** it is refused and nothing is written.

---

### User Story 3 - Non-flaky budgets (Priority: P1)

A maintainer wants budgets that catch real slow-downs without failing because the machine is busy (up to eight
build-and-test jobs share the development machine). The default test gate applies only generous ceilings that a
loaded machine and an unoptimized Debug build still meet. Tight budgets derived from the Release baseline run only
when explicitly enabled, and only on a Release build.

**Independent Test**: the default gate runs the ceiling check in Debug, Release and the core-only build; the
budget logic itself is checked with synthetic samples, both under and over budget.

**Acceptance Scenarios**:

1. **Given** the default gate, **Then** each workload's median must be at most M times the Release baseline median plus 2 seconds (M = 100 for optimized builds, M = 1000 for unoptimized Debug builds, whose measured slowdown is recorded as evidence), and peak memory at most 4 times the baseline peak plus 512 MiB, with a reduced repetition count. The `idle` start-up workload has a memory budget only.
2. **Given** the opt-in tight tier on a Release build, **Then** each workload's median must be at most 1.5 times the baseline median plus 5 ms, its p95 at most 2.5 times the baseline p95 plus 10 ms, and peak memory at most 1.5 times the baseline peak plus 32 MiB.
3. **Given** synthetic samples exceeding a budget, **Then** the budget check reports the workload, the statistic, the measured value and the limit, and fails.
4. **Given** the tight tier on a non-Release build, **Then** it refuses to evaluate and does not report a pass.

---

### User Story 4 - Honest scope for unavailable measurements (Priority: P2)

Some requested workloads cannot be measured in this environment: Claude or other provider orchestration needs
an opted-in provider and credentials, and local inference on an A6000 GPU needs an approved, installed model.
The profile states these as "not measured" with the reason, and never estimates them.

**Acceptance Scenarios**:

1. **Given** the profile report and documentation, **Then** provider orchestration and A6000 local inference are listed as not measured, with the reason, and no number is given for them.

### Edge Cases

- Repetitions < 1 or warm-ups < 0 are usage errors; an unknown workload name is a usage error.
- Peak memory unavailable (non-Windows build) is reported as unknown and never as zero; the memory budget is then not evaluated and this is stated.
- A baseline missing a workload that the budget check needs is an error, not a skip.
- Timer resolution: values are reported in milliseconds with microsecond precision; workloads shorter than the timer resolution are not expected (all measured workloads take at least about 0.1 ms).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The profiler MUST measure at least these workloads: reference-song generation, a short song generation, MGL compile of the reference plan, MGL compile of the five-minute corpus song, the baseline metric set and the full metric registry on the reference song, a small evolution run, and MIDI export plus import of the reference song; additionally the start-up footprint (`idle`) and the MG-288 hand-built regression cases with their metrics.
- **FR-002**: Each workload MUST run a configurable number of warm-up runs (excluded) and repetitions; the report MUST include n, min, p50, p95, max and mean wall time, using nearest-rank percentiles (p-th percentile = sorted sample at index ceil(p x n) - 1).
- **FR-003**: Each repetition MUST produce an output hash; all repetitions of a workload MUST produce identical hashes, otherwise the run fails.
- **FR-004**: Peak memory MUST be measured per workload in a process that runs only that workload, where the platform exposes it (Windows peak working set and peak private bytes); otherwise it is reported unknown.
- **FR-005**: The report MUST include notes produced or processed and note throughput (notes per second at the median time) and the external cost (provider calls, tokens, money), which for these workloads is a measured zero.
- **FR-006**: Baselines MUST record machine, compiler, build configuration, source revision, date, repetitions, warm-ups and a load note, and MUST never be overwritten.
- **FR-007**: The default gate MUST apply only the generous ceiling tier; the tight tier MUST be opt-in and Release-only.
- **FR-008**: The budget logic MUST be tested with synthetic samples, both within and over budget.
- **FR-009**: Documentation MUST quote only stored baseline numbers, name the measured machine, and list provider orchestration and A6000 local inference as not measured.
- **FR-010**: The profiler MUST be Qt-free and network-free and MUST build and run in the core-only build.

### Key Entities

- **Workload**: name, description, run() returning output hash and note count.
- **Sample set**: warm-ups, repetitions, wall times, hash, notes, peak memory.
- **Baseline**: machine block, build block, per-workload statistics, load note.
- **Budget tier**: ceiling (default) or tight (opt-in), with stated multipliers and offsets.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 8 workloads are profiled with p50 and p95, peak memory and throughput in a stored baseline.
- **SC-002**: The default gate's ceiling checks pass in Debug, Release and the core-only build while other builds run concurrently (no failure in the gate runs of this feature).
- **SC-003**: Budget logic tests detect 100% of synthetic over-budget cases and accept the within-budget cases.
- **SC-004**: Every number in the performance documentation for this feature traces to the stored baseline, which names one measured machine; unmeasured workloads are listed with a reason.

## Assumptions

- The development machine runs concurrent builds; the baseline records this as a load note and uses the median as the budget statistic because it is robust to occasional slow repetitions.
- Release is the configuration for baselines and tight budgets; Debug is checked only against ceilings.
- Previous measurements (MG-075, MG-124) remain valid history and are not changed.

## Non-Goals

- No optimization of engines; no change to production source.
- No measurement of provider orchestration or GPU inference (not available; reported as not measured).
- No performance claims for other machines.
