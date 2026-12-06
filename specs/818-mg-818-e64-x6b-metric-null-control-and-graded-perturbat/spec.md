# Feature Specification: E64 X6b metric null control and graded perturbations on varied material

**Feature Branch**: `feat/mg-866-e64`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-818 (R6-228), theme T31 (Recorded LLM plans); kind experiment; cost offline. Runs the preregistered entry
E64 (docs/lab/round6/experiments-r6.md#e64, entry sha256
`a357893fba1419b38e7794d5d982624a73a8d5eb8768f68361f22fc0e38ae926`) unchanged. Informs paper reasons C13-R1, C13-R4;
moves no claim reason (evidence weight check, no Holm family).

## Divergence note

Pre-built before MG-769 under schedule rule 1; pass needs the frozen-build run after MG-769 (R6-230 evidence build), in
bulk through MG-786 where possible. Specify..implement ran and the named test passes on development fixtures only (a
simulated studio CLI with planted outcomes and a bounded dry run of the real E64 entry on a planted root with the slot's
Release binaries; dry runs, never of record). The holdout is never read. The registered run and its result
docs/lab/engineering/rounds/round6/results/E-64/result.md and perturbations.json remain the only open task.

## Why

The paper (C13) uses the metric registry as a set of instruments. The X6 study perturbed songs of the fallback preset
only and had no null control, so a metric that moves for reasons other than musical content (serialisation, parsing,
rendering) could not be told apart from one that responds to the music. E64 adds both controls on the 24 varied R6-004
songs: a re-serialisation that changes no musical content (no registry metric may move) and three graded strengths of
three perturbation kinds, with the metrics expected to move listed before the run.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Why R6-004 songs and not the recorded plans? → A: The recorded plans are units X8 already analysed; the R6-004
  songs are varied, new material and avoid the fallback-preset concentration of X6.
- Q: Where are the expected metrics listed? → A: Per perturbation kind, frozen in the analysis before the run and
  written to perturbations.json with the run; a later edit changes the frozen analysis hash.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; no LLM data are read (the R6-004 songs are fixtures); no mock or paid arm.
- Q: Which re-serialisation is the null control? → A: (lead decision, reversible) both round trips the studio offers
  without edits: the project format (the whole song, plan included) compared with the song, and the SMF format (export,
  re-import, export again) compared with the first SMF. The first crossing from plan text to SMF drops the chord map and
  section plan, which SMF cannot carry; that is a content loss of the format, so it is described (metrics turned unknown,
  named) and never counted as a null violation. Both round trips form the one null control per song (24 null cells).
- Q: What are the three strengths? → A: (lead decision, reversible) note displacement: 5%, 15%, 30% of pitched
  non-drum notes moved by +-1 or +-2 semitones; voice transposition: the highest pitched track up 1, 3 and 6 semitones;
  rhythmic jitter: every onset shifted by a uniform random amount of at most 1/24, 1/12 and 1/6 of a quarter note,
  durations kept. Random draws use seed 20261203 + song number.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Null control: re-serialisation moves no metric (Priority: P1)

The agent runs E64 through the preregistered runner. For each of the 24 R6-004 songs the studio exports the song and
re-imports the export without edits; every registered metric (`studio analyze --all`, R6-069, the R6-005 report) of the
re-imported song is compared with the value before the round trip.

**Why this priority**: the null control is the primary, and its invariant decides the outcome.

**Independent Test**: `research.r6_e64` (simulated studio CLI, planted null violation).

**Acceptance Scenarios**:

1. **Given** round trips under which no metric value changes, **When** the analysis runs, **Then** the primary
   (number of registry metrics that move under the null control on any song) is 0 and the outcome is `support`.
2. **Given** one metric that changes value (or changes between known and unknown) on one song under the null control,
   **When** the analysis runs, **Then** that metric and song are named, the metric is marked invalid until fixed, and the
   outcome is `contrary` (any single violation fails the check).

### User Story 2 - Graded perturbations with pre-listed expected metrics (Priority: P2)

For each song, three perturbation kinds (note displacement, transposition of one voice, rhythmic jitter) are applied at
three strengths. The metrics expected to move for each kind are fixed in the analysis before the run. Per expected metric
the share of songs with a monotone response across the strengths and the Spearman rank correlation between strength and
change are reported; metrics that move without being expected are named.

**Why this priority**: the secondaries describe sensitivity; they never decide the outcome.

**Independent Test**: `research.r6_e64` (simulated responses: monotone, non-monotone, unexpected mover).

**Acceptance Scenarios**:

1. **Given** an expected metric whose change grows with strength on every song, **When** the analysis runs, **Then** its
   monotone share is 1 and its Spearman value is positive.
2. **Given** a metric not in the expected list that moves under a perturbation, **When** the analysis runs, **Then** it
   is named under that perturbation kind as an unexpected mover.
3. **Given** a perturbation that produces no change in an expected metric, **When** the analysis runs, **Then** the
   metric is reported with monotone share 0 (described, not failed).

### User Story 3 - Not estimable instead of a guess (Priority: P3)

**Acceptance Scenarios**:

1. **Given** a build without `studio analyze` or `studio export`, **When** E64 runs, **Then** the outcome is
   `not_estimable` with the reason and a coverage table; nothing is contacted.
2. **Given** a crash or timeout on one cell, **When** the analysis runs, **Then** the cell is excluded, counted and
   listed, and the outcome is `not_estimable` (the census is incomplete).

### Edge Cases

- A metric that is unknown both before and after a round trip has not moved.
- A metric unknown in one form and known in the other has moved.
- The crossing from the plan text to a Standard MIDI File drops the chord map and section plan (content the SMF format
  cannot carry): it is not a re-serialisation without content change and is reported as a described format loss, not as
  a null violation (see Clarifications).
- Perturbations never change drum notes' pitches (a drum pitch is an instrument choice); jitter moves drum notes too.
- A perturbation that cannot be applied (for example a song with no pitched voice) is a not-observed cell.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E64 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  `midigenesis_ws studio` commands with JSON output.
- **FR-002**: Units: the 24 R6-004 main songs x (1 null control + 3 perturbation kinds x 3 strengths) = 240 cells.
- **FR-003**: Null control: per song, the full-song project round trip (export as project, re-import) is compared with
  the song itself, and the SMF round trip (export as SMF, re-import, export again) is compared with the first SMF. A metric
  moves when its value differs or its known/unknown state differs.
- **FR-004**: Primary: the count of distinct registry metrics that move under the null control on any song (invariant 0;
  support predicate `metrics_moved_under_null == 0`).
- **FR-005**: Perturbations: note displacement (a share of pitched notes moved by one or two semitones), transposition of
  one voice (the highest pitched track) by a growing interval, rhythmic jitter (every onset shifted by a bounded random
  amount, duration kept); three strengths each; strengths, seeds (20261203 family) and the expected metrics per kind are
  frozen in the analysis before the run and written to perturbations.json. Before a song's perturbation cells, the
  unperturbed SMF re-written by the experiment's writer (writer identity) is scored; if any metric moves against the
  studio's SMF, that song's perturbation cells are not observed (`writer_moved`).
- **FR-006**: Secondaries (descriptive): per kind and expected metric the share of songs with a monotone response
  (|change| non-decreasing over the three strengths and non-zero at the top strength), the Spearman rank correlation
  between strength and |change| over all songs, and the named unexpected movers per kind.
- **FR-007**: Outcome: `contrary` when the primary is above 0 (the moving metrics and songs named and marked invalid
  until fixed; an observed violation decides even if other cells are not observed); otherwise `not_estimable` when a
  cell is not observed (a perturbation that cannot be applied included); otherwise `support`. `null` is not used
  (check). No test, no interval, no p.
- **FR-008**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; each is counted
  and listed; no exclusion based on a metric value.
- **FR-009**: No provider, no network, 0 USD; the holdout is never read.
- **FR-010**: Every song the experiment writes or exports (round trips, writer identity, perturbed songs) is kept as
  an importable file in the runner's songs folder with a sha256 index; only paths and hashes are committed.

### Key Entities

- **Cell**: song, arm (null or kind x strength), status, metric values, moved metrics.
- **Perturbation record** (perturbations.json): kinds, strengths, seeds, expected metrics, per-cell note counts changed.
- **E64 result**: outcome, primary (moved metrics under null, named), graded table, unexpected movers, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every one of the 240 cells is observed or listed in the coverage table.
- **SC-002**: 100% of planted null violations are named and end `contrary`.
- **SC-003**: The expected metrics are fixed before any run (in the frozen analysis) and every perturbation cell reports
  them.
- **SC-004**: 0 provider or network contacts in every run.
- **SC-005**: `research.r6_e64` passes.

## Assumptions

- The R6-004 songs are tests/fixtures/r6/main/songs/main-01..24.mgl (plan text), compiled by the studio with its frozen
  seed.
- `studio analyze --all --input FILE` reports every registered metric with null for unknown values; `studio export
  --format mgproj|mid` writes the song in that format; both accept plan text, SMF and project files.
- Perturbed songs are written as SMF by the experiment (standard file format, no product change) and scored with the same
  `studio analyze`; a writer identity check (the unperturbed SMF re-written by the experiment) must move no metric,
  otherwise the perturbation cells are not estimable.
- No recorded LLM data are used (the R6-004 songs are fixtures); the R6-220 loader is therefore not called.

## Notes: preregistration mismatches (E64 and the ledger entry)

Recorded for the research lead; docs/lab/round6/ is not edited by engineering.

1. Null control: E64 says "re-serialise only (export and re-import without edits)" and counts 1 null per song. The
   analysis runs two round trips per song (project format against the song, SMF against the first SMF) as that one
   null cell (lead decision, reversible).
2. Format loss: E64 does not mention that the crossing from plan text to SMF drops the chord map and section plan (on
   main-01, 20 metrics turn unknown or change). The analysis describes it (`format_loss`) and does not count it as a
   null violation; counting it would mark those metrics invalid for a format's capacity, not for instability.
3. Spearman: E64 says "Spearman rank correlation between strength and change"; the analysis uses |change| (metrics
   move in different directions) and strength levels 1..3, pooled over songs.
4. Voices: E64 says "transposition of single voices"; the analysis transposes one voice per song (the highest pitched
   non-drum track).
5. Recorded data: the R6-228 plan prompt says the runner "reads recorded data only through the R6-220 loader"; E64 uses
   no recorded LLM data (fixtures only), so the loader is not called.
6. Evidence: the ledger names results/E-64/perturbations.json; the analysis writes it in the run folder and the run of
   record copies it there with result.md (T011).
