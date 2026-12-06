# Feature Specification: Counterfactual planted-fault critique harness

**Feature Branch**: `feat/mg-747-804-critique-check`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-748 (R6-161) Counterfactual planted-fault critique harness. Theme T27; informs C04-R3,
C06-R4, C06-R1 (moves no claim reason). A critique can be tested by intervention: planted fault in, mention expected;
fault removed, mention expected to stop. Construct stated narrowly: support of critique statements by measured facts and
sensitivity to planted counterfactuals, not faithfulness to model internals and not musical judgement. Basis: Atanasova
et al. 2023, doi:10.18653/v1/2023.acl-short.25; Lanham et al. 2023, arXiv:2307.13702; Turpin et al. 2023,
arXiv:2305.04388. Acceptance: the harness scores a hand-built answer key exactly; the fault-to-metric mapping table is
frozen before any run; the mock arm runs at 0 USD with label mock. Failure that must be detectable: scoring disagrees
with the answer key, or the mapping table changes after data are seen. Tests: core.r6_critique_counterfactual,
cli.r6_critique_counterfactual."

## Clarifications

### Session 2026-12-06

- Q: Which fault sizes are planted? → A: Two sizes per class (2 bars and 8 bars), frozen in the fault list.
- Q: What counts as a mention? → A: Metric family and locator overlap; text-only mentions without a locator do not count.
- Q: Why include a guard-fact arm? → A: The critic measures deviation from the song's own median; guard facts check brief bands, so the arms separate the two detector designs.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Score a critic by planted faults (Priority: P1)

An experiment runner (E47) or an agent picks a song, and for each fault class of the frozen fault list (register
collision, off-key notes, leap insertion lowering stepwise motion, density spike, flattened velocity, bass on non-chord
tones) and each size, plants the fault, runs the critic arms on the faulted song and on the original (the fix), and gets
per pair and arm whether the fault was mentioned at its place (expected metric from the frozen mapping table, location
overlapping the planted bars within one bar, right track), whether the mention persisted after the fix, and the
random-locator baseline.

**Why this priority**: this is the intervention test E47 rests on.

**Independent Test**: `core.r6_critique_counterfactual` on fixture songs and the hand-built answer key.

**Acceptance Scenarios**:

1. **Given** the hand-built answer key (findings, planted labels and the expected mention, persistence and baseline
   values), **When** the harness scores it, **Then** every item equals the key exactly.
2. **Given** the frozen mapping table, **When** the harness runs, **Then** it checks the table's hash against the frozen
   value and refuses to score with a changed table.
3. **Given** a song and a fault class and size, **When** planted twice with the same seed, **Then** the faulted songs and
   labels are byte-identical, and the label names the class, size, track and bars.
4. **Given** the mock commentary arm, **When** it runs, **Then** it is labelled `mock`, costs 0 USD and contacts nothing.
5. **Given** a finding with the expected metric at the planted bars on another track (a track finding), **When**
   scored, **Then** it is not a mention; a bar finding (all tracks) at the planted bars is.
6. **Given** a fault that cannot be planted in a song (no eligible track or bars), **When** the harness runs, **Then**
   the pair is listed as skipped with its reason, never scored.

---

### User Story 2 - Run it from the studio command line (Priority: P1)

`midigenesis_ws studio critique counterfactual --input <song>` runs the harness on the song (optionally limited to
classes, sizes and arms, with a seed) and prints the pairs, per-arm summaries and an outcome in `result.outcome`.

**Why this priority**: every experiment action goes through the studio CLI (R6-061).

**Independent Test**: `cli.r6_critique_counterfactual`.

**Acceptance Scenarios**:

1. **Given** a song, **When** the command runs, **Then** it exits 0 with outcome `scored` (every requested pair scored)
   or `incomplete` (some pair skipped), the mapping-table hash and the fault-list version.
2. **Given** the same song, seed and options twice, **When** run, **Then** the `result` is byte-identical (the envelope's
   revision id of the song import is per run).
3. **Given** an unknown class, size or arm, **When** run, **Then** exit 2 (`studio.usage.*`); **Given** no song, exit 2.

### Edge Cases

- A song shorter than the fault size: that size is skipped for the song (`too_short`).
- No bass track: register collision and bass-on-non-chord-tones are skipped (`no_bass`); no chords:
  bass-on-non-chord-tones is skipped (`no_chords`); no pitched target track (`no_track`); no window with at least two
  editable notes (`no_eligible_window`).
- A class without guard facts (density spike, flattened velocity): the guard arm is `not_applicable` for its pairs and
  they leave the guard arm's denominators.
- A critic arm with no findings: mention false; baseline 0.
- The baseline is the expected mention rate when each finding of the expected metrics is placed at a uniformly random
  start bar (its width kept); it is computed exactly, so it does not depend on a random draw.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fault list MUST be frozen in this feature: six classes (`register_collision`, `off_key_notes`,
  `leap_insertion`, `density_spike`, `flattened_velocity`, `bass_non_chord_tones`) and two sizes (2 and 8 bars), each
  planted deterministically from (song, class, size, seed), never editing a locked note or track, with a label from construction (class, size, track, first and
  last bar, edited notes, input and output hashes); faults are an addition to the R6-018 planting library.
- **FR-002**: The fault-to-metric mapping table (class -> expected metric ids, guard-fact names and the frozen guard
  bands) MUST be committed as `tests/r6/critique/counterfactual/mapping.json` (LF) and embedded byte-identically in the
  harness with the sha256 of those bytes frozen in code before any run; a table whose hash differs is refused before any
  arm runs (CLI `studio.validation.mapping_changed`, exit 5; nothing is scored).
- **FR-003**: Arms: independent critic at thresholds 0.10, 0.15 and 0.25; guard-fact detector (per track and section,
  frozen bands); diagnosis tool (the localisation behind MCP `evaluate.diagnose` on each expected metric); mock
  commentary carrying the critic's findings at 0.15 (labelled `mock`, 0 USD).
- **FR-004**: Mention: a finding of the class's metric family (its expected metric ids in the mapping table, or its
  guard facts for the guard arm) whose bars overlap the planted bars widened by one
  bar on each side, on the planted track (or a bar or section finding covering all tracks). Text without a locator never
  counts. Persistence: the same mention test on the original song (after the fix); the persistence rate is persisted pairs
  among mentioned pairs. A finding of the expected family on a track other than the planted one is not counted.
- **FR-005**: Random-locator baseline: per pair and arm, the exact probability that at least one expected-metric finding
  mentions the fault when each such finding's start bar is drawn uniformly over the song (widths kept). This is the exact
  limit of the E47 entry's 1,000-permutation baseline; the deviation is a recorded reversible lead decision that MG-803
  (E47 analysis) states.
- **FR-006**: `studio critique counterfactual` MUST follow the R6-061 table: exit 0 with `result.outcome`
  `scored` | `incomplete` (a skipped pair is a result, not an error); usage errors (unknown class, size or arm,
  no song) `studio.usage.critique_counterfactual` exit 2 (positional words: the studio's shared params check,
  `studio.usage.params`, exit 2, nothing run); an unreadable mapping file `studio.io.mapping`
  exit 3; a changed mapping `studio.validation.mapping_changed` exit 5; song errors keep their codes. Read-only. The seed
  is the studio `--seed` (default 0).
- **FR-007**: The `result` MUST be byte-identical across runs for the same inputs (no clock, path or machine data); the
  envelope's revision id of the song import is per run and is not part of the result.
- **FR-008**: Offline only: zero outbound connections, 0 USD; the mock arm is a pipeline check, never a model result;
  Qt-free core.
- **FR-009**: Evidence: `core.r6_critique_counterfactual` and `cli.r6_critique_counterfactual` logs, the answer key
  `tests/r6/critique/counterfactual/answer-key.json` and the mapping table `tests/r6/critique/counterfactual/mapping.json`.

### Key Entities

- **Fault label**: class, size, song, seed, track, first bar, last bar, edited note ids, input and output hashes.
- **Mapping row**: class, expected metric ids, expected guard-fact names.
- **Pair result**: class, size, status (scored | skipped), reason, label, per arm {status, mentioned, persisted,
  baseline, findings counted, points away (counted findings but none at the fault, RT-C05-1)}.
- **Arm summary**: arm, label (`offline` | `mock`), pairs, mentioned, recall, persisted, persistence rate, mean
  baseline, points away; the mock arm adds carry-through (share of pairs where mock and critic at 0.15 agree on
  mentioned).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of answer-key items scored exactly as the key.
- **SC-002**: A changed mapping table is refused in 100% of trials.
- **SC-003**: Planting and the command's `result` are byte-identical across two runs.
- **SC-004**: The mock arm reports cost 0 and label `mock` in every result.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(core\.r6_critique_counterfactual|cli\.r6_critique_counterfactual)"`
  passes (2 tests).

## Assumptions

- MG-741 (matcher) and MG-723 (splitter) are on this branch; MG-747 (guard) is built first in this group.
- Faults are new classes beside the MG-681 seeded-fault suite (whose frozen classes stay unchanged).
- The arms reuse shipped offline pieces unchanged: the independent critic (default metrics), the metric localisation
  behind `evaluate.diagnose`, the specialist guard facts and the MG-723 splitter (mock arm).
