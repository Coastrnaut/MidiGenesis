# Feature Specification: E59 trivial-generator controls for the headline metrics, per provider and one import path

**Feature Branch**: `feat/mg-866-e59`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-815 (R6-223), theme T31 (Recorded LLM plans); kind experiment; cost offline. Runs the preregistered entry
E59 (docs/lab/round6/experiments-r6.md#e59, entry sha256
`f6f839ce2afdd5ba7ab4709a3afddda5f4966452e6fcfd29c6bc2bebf2d6de40`) unchanged. Weight contrast, claim family C13-R1;
may move claim reason C13-R1 (informs C13-R2, C02-R4).

## Divergence note

Pre-built before MG-769 (CLAUDE.md schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through
MG-786 where possible. Specify..implement..converge ran and the named test passes on development fixtures only (a
simulated studio CLI with planted outcomes, and a bounded dry run of the real E59 entry on a planted root with the
slot's Release binaries; dry runs, never of record). The holdout is never read. The registered run on the R6-230
evidence build and its result docs/lab/engineering/rounds/round6/results/E-59/result.md and per-metric.json remain the
only open task ("run of record: waits on MG-769 (evidence build freeze); pass needs the frozen-build run").

## Why

The paper (C13) uses a composite score and a set of headline metrics. A metric that ranks a constant chord, an
arpeggio loop or random notes like a song carries no information about songs. E59 is the known-bad control the paper
audit asked for: every arm (real songs, recorded LLM plans and the three trivial generators) enters through one import
path so that metrics that read declared structure cannot separate by representation.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Why trivial generators? → A: A metric that ranks a constant chord or random notes like a song carries no
  information about songs; this is the known-bad control the paper audit asked for.
- Q: Why one import path? → A: The legacy import has no sections and no chord map; scoring natively compiled
  references against imported controls would separate representation, not music.
- Q: Which metrics are headline? → A: The composite (primary) and every metric the paper cites, listed in the entry
  before the run.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader) labelled with model and date.
- Q: Where does the composite come from when the studio analysis of a build reports none? → A: (lead decision,
  reversible; recommended, conservative) the primary is `not_estimable` with that reason; the analysis never computes
  its own composite and never calls a program outside the studio CLI. The composite is read from the studio analysis
  result (`result.composite.score`, or a report metric with id `composite`) when the build reports one.
- Q: Which direction does each metric claim? → A: from the R6-006 cards: metrics of kind `conformance` or `guard`
  claim "higher is better" (their cards name what a higher value means and that low values warn); `descriptor`
  metrics claim no direction and are reported two-sided (AUC of songs over controls and its distance from 0.5),
  descriptively. The composite claims higher.
- Q: Which headline metrics when the entry lists none? → A: an optional list provided by research beside the analysis
  (`headline.py`, `HEADLINE = [...]`); without it, every metric with a claimed direction, recorded as a deviation.
- Q: What exactly do the trivial generators write? → A: one-track SMF, 480 ticks per quarter, the reference song's first
  tempo and metre and its length in quarter notes (rounded up to a whole bar), C major, velocity 80 unless random;
  chord: one diatonic triad (degree chosen by the seed) struck every beat; arpeggio: a diatonic triad arpeggio in
  eighths looping over a four-chord diatonic cycle chosen by the seed; random: one note per eighth, pitch uniform in
  36..96, length uniform 1..4 eighths, velocity uniform 40..110 (the core's RandomStream, seeded per item).
- Q: When is the outcome `contrary`? → A: when for some generator the composite AUC's 95% interval lies wholly below
  0.5 (a trivial generator outranks the real songs); this takes precedence over `null`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Composite separation from trivial controls (Priority: P1)

The agent runs E59 through the preregistered runner. The 24 R6-004 songs are realised as SMF; three trivial generators
(constant repeated chord, diatonic arpeggio loop, uniform random notes) write SMF controls at each song's length and
tempo for three seeds; every file is imported into a fresh workspace through the product's legacy MIDI import and
scored by the studio CLI; the composite's separation of songs from each generator is tested against 0.75.

**Why this priority**: this is the experiment's primary question and the only part that can move C13-R1.

**Independent Test**: `research.r6_e59`.

**Acceptance Scenarios**:

1. **Given** composite scores on which every song outranks every control, **When** the analysis runs, **Then** the
   AUC against each generator is 1, the primary raw p (largest of the three one-sided p values) is below 0.05 and the
   outcome is `support`.
2. **Given** composite scores on which one generator is indistinguishable from the songs, **When** the analysis runs,
   **Then** that generator's AUC is near 0.5, the primary raw p is above 0.05 and the outcome is `null`.
3. **Given** composite scores on which a generator outranks the songs (AUC below 0.5 with its upper interval limit
   below 0.5), **When** the analysis runs, **Then** the outcome is `contrary` and the generator is named.
4. **Given** a build whose studio analysis reports no composite, **When** E59 runs, **Then** the outcome is
   `not_estimable` with that reason and a coverage table; the per-metric secondaries are still recorded.

### User Story 2 - Per-metric separation per reference set (Priority: P2)

For each registered metric with a claimed direction and for each headline metric, the agent records the AUC per
generator with its interval, per reference set (R6-004 songs; Claude plans; Qwen plans), and names the metrics that
rank a trivial generator above the reference median.

**Why this priority**: the paper names the headline metrics that do and do not separate.

**Independent Test**: `research.r6_e59` (planted per-metric tables).

**Acceptance Scenarios**:

1. **Given** a metric whose control values lie above the reference median, **When** the analysis runs, **Then** it is
   named under that generator and reference set.
2. **Given** recorded plans of two providers, **When** the analysis runs, **Then** each provider is a separate
   reference set with prompt-cluster intervals; the providers are never pooled or contrasted.
3. **Given** recorded sources absent from the checkout, **When** E59 runs, **Then** the recorded-plan reference sets
   are `not_estimable` with that reason; no cell is synthesised.

### Edge Cases

- A crash (exit code recorded) or timeout is a pre-declared technical failure: excluded, counted and listed in
  attempts.jsonl; never an exclusion on a metric value.
- A metric unknown for an item is left out of that metric's AUC for that item (counted), never read as 0.
- A recorded plan whose file hash differs from its cell is excluded by the loader and listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E59 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  `midigenesis_ws studio` commands with JSON output.
- **FR-002**: Arms: the 24 R6-004 songs (primary reference), the accepted recorded plans per provider (secondary
  references, one reference set per provider, clustered by prompt), and 72 controls per generator (24 song lengths and
  tempi x seeds 20261203, 20261204 and 20261205; 216 controls). References are realised with seed 20261203 (R6-004
  songs) or their recorded cell seed (recorded plans).
- **FR-003**: Every arm MUST be scored as an SMF file through the same legacy MIDI import into a fresh workspace;
  references are realised to SMF first.
- **FR-004**: Primary: per generator the composite AUC of songs over controls in the composite's claimed direction
  (higher), with a one-sided bootstrap p of AUC <= 0.75 (10,000 resamples, seed 20261203, items resampled within set)
  and a 95% interval; the primary raw p is the largest of the three (intersection-union); one raw p only; the primary
  estimate and interval are those of the generator with the largest p; MDE AUC 0.90 at the family level (E59 power
  statement, RP-175).
- **FR-005**: Outcome: `support` when the primary raw p < 0.05 and every generator's AUC > 0.75 (the support
  predicate is judged on the Holm-adjusted p in R6-090; the runner records the raw p); `contrary` when some
  generator's composite AUC 95% interval lies wholly below 0.5 (precedence over `null`); `null` otherwise; `not_estimable` with reason and
  coverage when the composite or a primary cell is not observed.
- **FR-006**: Secondaries: per-metric AUC per generator per reference set with intervals (percentile bootstrap within
  set for songs, prompt-cluster bootstrap for recorded plans), a raw p with an id for each headline metric; metrics
  ranking a generator above the reference median (named: a directed metric whose control median is above the
  reference median in its claimed direction); registry-wide share (descriptive: the share of metrics with known values
  whose AUC against the generator is at least 0.75 in the claimed direction, or for descriptors at least 0.25 away
  from 0.5).
- **FR-007**: Metric directions come from the R6-006 metric cards: `conformance` and `guard` metrics claim higher;
  `descriptor` metrics claim none and are reported two-sided and descriptively (no p).
- **FR-008**: The control SMF files and their sha256 values are written before any scoring; the per-metric table is
  written as per-metric.json beside the result.
- **FR-009**: No provider, no network, 0 USD; recorded plans only through the R6-220 loader with every plan file
  checked against its cell's mgl_sha256; Claude and Qwen never pooled or compared.
- **FR-010**: No adjusted value in the result (Holm runs once in R6-090).
- **FR-011**: No prompt, reply or plan text enters any output; recorded items are named by cell id, provider, prompt id
  and hashes only.

### Key Entities

- **Item**: arm (reference set or generator), unit (song, plan cell or control), seed, SMF sha256, metric values.
- **Separation row**: metric, generator, reference set, AUC, interval, p (headline only), above-median flag.
- **E59 result**: outcome, primary (composite AUC per generator, raw p, interval, MDE), secondaries, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every planned item (24 songs, 216 controls, every accepted recorded plan) is scored or listed in the
  coverage table.
- **SC-002**: 100% of planted outcomes (support, null, contrary, missing composite) end in the expected outcome class.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e59` passes.

## Assumptions

- `studio analyze --all --input FILE.mid` imports the SMF into a fresh in-memory workspace through the legacy import
  (readLegacy + importLegacy) and reports every registered metric (R6-069 over the R6-005 engine).
- The MG-086 composite is reported by the legacy `midigenesis analyze` only, which the runner may not call; the
  analysis reads a composite from the studio analysis result when the build reports one (adapter checked on the
  frozen build), else the primary is `not_estimable` (see Notes).
- The headline metrics beyond the composite are not listed in the frozen entry; the analysis uses an optional
  research-provided list beside it, else every metric with a claimed direction (recorded as a deviation).

## Notes: mismatches with the preregistration and the plan entry

1. The entry and plan name `scripts/r6/controls/trivial.py` (prompts.md names `scripts/experiments/validity.py`); the
   generators live in `scripts/experiments/e59/analysis.py` (lead decision, reversible; owner few-files rule).
2. The composite named as primary is not exposed by any studio command on this build (only by the legacy
   `midigenesis analyze`); a product change (new MG id) is needed before the run of record, else E59 ends
   `not_estimable`.
3. The entry says the headline metrics are "listed in the entry before the run" but the frozen entry lists none.
4. The entry's secondary permutation test of AUC = 0.5 (10,000 permutations) is a two-sample label permutation; the
   validated `permutation_test` of stats.py is a paired sign-flip test, so the secondary is reported not computed.
5. "Secondaries Holm within the entry": the runner refuses adjusted values; raw p with ids are recorded and adjusted
   in R6-090.
6. The entry cites the loader at `scripts/r6/corpus/loader.py`; it now lives at `scripts/experiments/corpus.py`.
