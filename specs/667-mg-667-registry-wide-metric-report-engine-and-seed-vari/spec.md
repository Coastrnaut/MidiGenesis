# Feature Specification: Registry-wide metric report engine and seed variance

**Feature Branch**: `feat/mg-667-registry-report`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-667 (R6-005) Registry-wide metric report engine and seed variance. Why: theme T2 (Research instruments in CLI and MCP); informs paper reasons C03-R3, C20-R2, C13-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the whole registry and seed variance are reachable through one engine and the studio CLI (C03-R3, C20-R2). Acceptance: the engine reports every metric in the registry (count equals registry size); `studio analyze seeds --n 5` output is byte-identical across two runs; unknown values are labelled, never zero; no `analyze --all` code path exists outside this engine. Failure: count differs from the registry, a metric is silently dropped, or a second registry-wide evaluation path exists."

## Background

MidiGenesis keeps a versioned registry of song metrics (118 registered metrics at the time of writing, 39 of them the frozen
round-1 baseline). Round 5 widened the legacy `midigenesis analyze --all` output to the whole registry (paper/code
mismatch item 13). Round 6 experiments and agents need the same whole-registry view in the studio command family, plus a
measure of how much each metric moves when only the generation seed changes (seed variance), so that a difference
between two songs can be read against the spread one song shows across its own seeds. Every value stays a diagnostic,
never a quality judgement.

## Clarifications

### Session 2026-12-05

- Q: What output format does the seed-variance command use? → A: The R6-061 JSON envelope (`mg.studio.cli/1`); the result schema is in docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md.
- Q: Which bootstrap settings are used? → A: Bootstrap seed 20261203, 10,000 resamples, quantile type 7 percentiles, all recorded in the output.
- Q: Is a `midigenesis analyze --all` alias added for experiments? → A: Not added; experiments call only `midigenesis_ws studio ...`, and the legacy command keeps its current output so existing scripts do not change.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Whole-registry report from one engine (Priority: P1)

An experiment runner or agent evaluates a song and receives one entry per registered metric: identifier, family, kind,
value, raw value, units, confidence, an explicit unknown label and the explanation. The number of entries always equals
the number of registered metrics, in registry order.

**Why this priority**: Every other registry-wide report (seed variance here, the studio `analyze --all` of R6-069, the
legacy `midigenesis analyze --all`) depends on this one engine; a dropped metric would silently bias every experiment.

**Independent Test**: `core.r6_registry_report` evaluates the bundled fixture songs and an empty song, compares the
entry count and order with the registry, checks the unknown labels and scans the host sources (scenarios 1-3 and 5);
`cli.r6_studio_analyze_seeds` compares the legacy `analyze --all` output with goldens captured before the change
(scenario 4).

**Acceptance Scenarios**:

1. **Given** the metric registry with R registered metrics and a fixture song, **When** the registry-wide report is
   computed, **Then** it holds exactly R entries, one per registered identifier, in registry order, each with its family
   and kind from the registry.
2. **Given** a song with no notes (every metric that needs notes is unknown), **When** the report is computed, **Then**
   every such entry is labelled unknown and its value is reported as absent (JSON `null`), never as 0, and the report
   still holds R entries.
3. **Given** the report of a song, **When** it is compared with the per-metric values the registry computes for that
   song, **Then** every known value is identical (no metric is recomputed differently or dropped).
4. **Given** the legacy command `midigenesis analyze --all FILE`, **When** it runs on a fixture song after this feature,
   **Then** its output is byte-identical to its output before this feature and its metric entries come from this engine.
5. **Given** the CLI, workspace CLI and MCP host sources, **When** they are scanned, **Then** no host evaluates the whole
   registry except through this engine (a second registry-wide evaluation path is detected and fails the test).

---

### User Story 2 - Seed variance through the studio CLI (Priority: P1)

An experiment runner calls `midigenesis_ws studio analyze seeds --spec song.mgl --n 5 --json` (or the same command on
`midigenesis_studio_core`). The command realises the generator spec (an MGL plan) once per seed 1..N, evaluates the
whole registry for every realisation and reports, per metric, how many seeds gave a known value, the mean, the sample
standard deviation and a 95% percentile bootstrap interval of the mean, inside the studio JSON envelope.

**Why this priority**: The seed spread is the reference against which experiment contrasts are read (C03-R3, C20-R2);
without it a metric difference between two plans cannot be told apart from seed noise.

**Independent Test**: `cli.r6_studio_analyze_seeds` runs the command twice on a fixture plan and compares the bytes with
each other and with a committed golden envelope; `core.r6_seed_variance` checks the statistics on hand-computed inputs.

**Acceptance Scenarios**:

1. **Given** a valid MGL plan and `--n 5`, **When** `studio analyze seeds --spec <plan> --n 5 --json` runs twice with
   the same arguments, **Then** both runs exit 0 and their `result` objects are byte-identical; **and when** both runs
   also pass the R6-061 determinism options `--clock` and `--seed`, **Then** the whole envelopes are byte-identical and
   equal the committed golden envelope, and `midigenesis_studio_core` prints the same bytes as `midigenesis_ws`.
2. **Given** the same command, **When** its result is read, **Then** it lists exactly R metrics in registry order, the
   seeds used (1..5), one score hash per realisation, the bootstrap settings (seed 20261203, 10,000 resamples, quantile
   type 7, 95% level) and the label `diagnostic, not quality`.
3. **Given** a metric that is unknown for some seeds, **When** the statistics are computed, **Then** they use only the
   known seeds and report the known and unknown counts; **Given** a metric unknown for every seed, **Then** mean, SD and
   interval are absent (`null`) with the label unknown, never 0.
4. **Given** hand-computed values (for example 1, 2, 3, 4, 5), **When** the seed-variance aggregation runs, **Then** the
   mean is 3, the sample SD is sqrt(2.5), and the interval lies inside [min, max] and is identical on every run.
5. **Given** a metric with a single known seed, **When** the statistics are computed, **Then** the mean is that value
   and SD and interval are absent (`null`), because a spread needs at least two values.
6. **Given** `--n 0`, `--n 101`, a non-numeric `--n`, a missing `--n` or a missing `--spec`, **When** the command runs,
   **Then** it exits 2 (usage) with a `studio.usage.*` error (`studio.usage.params` for a missing required parameter,
   checked against the command's catalog schema) and evaluates nothing.
7. **Given** a `--spec` file that does not exist, is not an MGL plan or does not compile, **When** the command runs,
   **Then** it exits with the existing studio code for that error (3 I/O for an unreadable file, 2 usage for a wrong
   file type, 5 validation for a plan that does not parse or compile) and prints no partial statistics.

---

### Edge Cases

- A metric whose values are identical across all seeds: SD 0 and interval [v, v].
- A spec whose realisations do not depend on the seed: every SD is 0; this is a valid result, not an error.
- Non-finite values never appear: a metric that cannot be computed is unknown, not NaN.
- The legacy `midigenesis analyze` without `--all` is untouched.
- The command contacts no provider and writes no file; `--dry-run` changes nothing in the result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide one registry-wide metric report engine that evaluates every registered metric for
  a song and returns exactly one entry per registered metric, in registry order, with identifier, family, kind, value,
  raw value, units, confidence, unknown label and explanation.
- **FR-002**: The engine MUST label insufficient-input values as unknown and every JSON rendering of the report MUST
  give them a `null` value; an unknown value MUST never be shown or aggregated as 0.
- **FR-003**: The engine's report MUST expose its entry count, and that count MUST equal the registry size; a mismatch
  is a defect detected by `core.r6_registry_report`.
- **FR-004**: The legacy `midigenesis analyze --all` MUST obtain its metric entries from the engine and MUST keep its
  output byte-identical; the default `midigenesis analyze` output MUST not change.
- **FR-005**: CLI, workspace CLI and MCP hosts MUST NOT evaluate the whole registry except through the engine; the scan in
  `core.r6_registry_report` fails when another host source calls the registry-wide computation directly.
- **FR-006**: The system MUST provide a seed-variance aggregation that, for N realisations of one generator spec,
  reports per metric, over its normalized value (0..1), the known count, unknown count, mean, sample standard
  deviation (n-1) and a 95% percentile bootstrap interval of the mean (bootstrap seed 20261203, 10,000 resamples, quantile type 7), using known values only.
- **FR-007**: The aggregation MUST be deterministic: identical inputs give identical numbers and identical rendered
  bytes on every run.
- **FR-008**: The studio command `studio analyze seeds --spec FILE --n N` MUST realise the MGL plan FILE with seeds 1..N
  (1 <= N <= 100), evaluate the registry for each realisation through the engine and answer in the studio JSON envelope
  (`mg.studio.cli/1`) with the result schema of docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md. The
  statistics are data in `result`: a completed run exits 0 whatever the values are; only the errors of FR-009 change
  the exit code.
- **FR-009**: The command MUST use only the existing studio exit codes and error-code families (usage 2, I/O 3, parse 4,
  validation 5); it MUST introduce no new exit code.
- **FR-010**: The command MUST be available in both studio hosts (`midigenesis_ws` and `midigenesis_studio_core`) with
  identical results, and `--spec FILE` MUST open the song envelope when neither `--project` nor `--input` is given.
- **FR-011**: The result MUST carry the label `diagnostic, not quality` and MUST contain no personal path and no credential
  (only the file name and sha256 of the spec).
- **FR-012**: The feature MUST stay offline: no provider call, zero outbound connections, no file written, 0 USD; offline behaviour does not change.
- **FR-013**: No `analyze --all` alias or second registry-wide command is added to the legacy `midigenesis` binary; experiments call only `midigenesis_ws studio ...`.

### Key Entities

- **Registry report**: the ordered list of metric entries for one song plus the registry size and schema version.
- **Metric entry**: identifier, family, kind, value or absent, raw value, units, confidence, unknown label, explanation.
- **Seed-variance summary**: the spec identity (file name, sha256), the seeds, per-seed score hashes, the bootstrap
  settings and one statistics row per registered metric (known/unknown counts, mean, SD, interval low/high or absent).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 7 metric reference fixture songs and an empty song the report holds exactly as many entries as there are registered metrics
  (118 at the time of writing), 0 missing and 0 extra.
- **SC-002**: Two runs of `studio analyze seeds --spec <fixture plan> --n 5 --json` produce byte-identical `result`
  objects, and with `--clock` and `--seed` byte-identical envelopes that equal the committed golden envelope on both hosts
  (0 differing bytes).
- **SC-003**: 0 unknown metric values are rendered as 0 in the report or the seed-variance summary.
- **SC-004**: 0 host sources outside the engine evaluate the whole registry (scan result), and the legacy
  `analyze --all` output on the fixture songs is unchanged (0 differing bytes against the pre-feature output).
- **SC-005**: The three named tests `core.r6_registry_report`, `core.r6_seed_variance` and `cli.r6_studio_analyze_seeds`
  pass in the Release suite.

## Assumptions

- The generator spec is an MGL plan (`.mgl` or `.json`), the same inputs the studio `--input` option accepts; a MIDI or
  project file has no seed and is refused as a usage error.
- Seeds are 1..N; a different seed range is out of scope.
- `studio analyze --all` is not part of this feature; R6-069 exposes this engine in the studio family later.
- Evidence of record: `cli.r6_studio_analyze_seeds` golden JSON and the `core.r6_registry_report` count log under
  `.autonomy/evidence/MG-667/`.
- Out of scope (preamble P2): Debug builds, paid or live-local provider calls, edits to docs/lab/paper/, ledger writes.
