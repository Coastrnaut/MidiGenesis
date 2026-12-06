# Feature Specification: Explanation consistency across seeds and repeats

**Feature Branch**: `feat/mg-747-804-critique-check`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-749 (R6-162) Explanation consistency across seeds and repeats. Theme T27; informs C06-R4,
C04-R3 (moves no claim reason). Explanation stability is measured: findings should change only when the facts they cite
change. Basis: Atanasova et al. 2023, doi:10.18653/v1/2023.acl-short.25; Lanham et al. 2023, arXiv:2307.13702; Turpin
et al. 2023, arXiv:2305.04388. Acceptance: repeat identity holds on fixtures; a constructed pair with an unchanged slice
and a shifted song median produces the expected flip count; output deterministic. Failure that must be detectable: the
consistency measure disagrees with the constructed flip counts. Tests: core.r6_critique_consistency,
cli.r6_critique_consistency."

## Clarifications

### Session 2026-12-06

- Q: Which seeds are compared? → A: Five per song from the 20261203 family (default 20261203..20261207; an experiment passes its manifest seeds with --seeds).
- Q: Is a flip a bug? → A: Not by itself; it is reported as a property of the typicality design (C06-R4).
- Q: What is an unchanged slice? → A: Same bars and track (and kind) with the local metric value equal at its stated precision (0.005 on the normalised scale).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measure whether findings change only when their facts change (Priority: P1)

An experiment runner (E48) or an agent gives a song and gets three consistency measures of the independent critic:
(a) repeat identity: the same song and options critiqued twice give identical findings and statement maps; (b) across
seeds of the same song plan: for every slice (same bars and track) whose local metric value is unchanged between two
seeds, whether its finding flips (flagged in one seed, not in the other), reported as the flip-without-local-change
rate; (c) across mock commentary seeds: whether the statement map (the statements' metrics, places and support labels)
changes although the facts do not.

**Why this priority**: E48's consistency secondary and the C06-R4 discussion of the typicality design rest on it.

**Independent Test**: `core.r6_critique_consistency` on fixtures and constructed pairs with known flip counts.

**Acceptance Scenarios**:

1. **Given** a fixture song, **When** it is critiqued twice with the same options, **Then** repeat identity holds
   (findings and statement maps identical).
2. **Given** a constructed pair of songs where one slice is unchanged and the rest of the song is changed so the song's
   typical (median) value shifts, **When** the pair is compared, **Then** the unchanged-slice count and the flip count
   equal the constructed values.
3. **Given** a constructed pair where nothing changes, **When** compared, **Then** zero flips.
4. **Given** the mock commentary at several mock seeds over the same facts, **When** the statement maps are compared,
   **Then** the number of changed maps is reported (expected 0 for a faithful mock).
5. **Given** the same inputs twice, **When** measured, **Then** the output is byte-identical.

---

### User Story 2 - Run it from the studio command line (Priority: P1)

`midigenesis_ws studio critique consistency --input <song.mgl>` compiles the song at several seeds (default five from
the 20261203 family), runs the three measures and prints them with an outcome.

**Why this priority**: every experiment action goes through the studio CLI (R6-061).

**Independent Test**: `cli.r6_critique_consistency`.

**Acceptance Scenarios**:

1. **Given** an MGL song, **When** the command runs, **Then** it exits 0 with `result.outcome` `measured`, the seeds
   used, the seed pairs, the unchanged-slice and flip counts per pair and in total, the rate, repeat identity and the
   mock map stability.
2. **Given** the same song and options twice, **Then** the `result` is byte-identical (the envelope's revision id is
   per run).
3. **Given** a bad seed list, **Then** exit 2 (`studio.usage.critique_consistency`); **Given** positional words, exit 2
   from the studio's shared params check (`studio.usage.params`, nothing run); **Given** no song, or a song that is not
   an MGL text, exit 2.

### Edge Cases

- A slice known in one seed and unknown in the other is not an unchanged slice (not counted).
- A song whose seeds compile to identical scores: every known slice is unchanged and flips are 0.
- Fewer than two seeds: usage error (a pair needs two).
- A seed whose compile fails: the command keeps the song's own error code (parse 4, validation 5).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Repeat identity MUST be measured: the critic's findings and the statement map of its mock commentary for
  the same song and options, computed twice, are compared for identity (true/false, with the first difference named). In the studio command,
  repeat identity and mock map stability are measured on the score of the first seed.
- **FR-002**: For two scores of the same plan, a slice is unchanged when it has the same kind, bars and track in both,
  is known in both and its local metric value differs by at most the stated precision (0.005 on the normalised scale);
  a flip is an unchanged slice flagged in one score and not the other at the critic threshold (0.15, the shipped
  value). The flip-without-local-change rate is flips / unchanged slices (null when no slice is unchanged).
- **FR-003**: The measure covers the critic's default metrics and all slice kinds (bar, track, phrase); counts are
  reported per metric and in total.
- **FR-004**: Mock map stability: the critic's findings rendered as mock commentary under each mock seed (seeds change
  wording and order only) are split and matched against the same facts; the statement map (metric, place, label per
  statement, order-free) is compared across mock seeds; the count of mock seeds whose map differs from the first is
  reported. The mock is labelled `mock`, costs 0 USD and is never a model result.
- **FR-005**: `studio critique consistency --input <song.mgl> [--seeds a,b,...]` MUST compile the song at each seed
  (default the five seeds 20261203..20261207), compare every seed pair (10 pairs for five seeds) and print the measures;
  exit 0 with `result.outcome` `measured`; usage errors exit 2 (`studio.usage.critique_consistency`: fewer than two
  seeds, a seed that is not a non-negative integer, a duplicate seed, no `--input`, an input that is not MGL text;
  positional words and an input of no studio format are refused earlier by the studio's shared checks,
  `studio.usage.params` and `studio.usage.input_format`, also exit 2 with nothing run); an unreadable song file exits 3 (`studio.io.input`); compile errors exit 4 (`studio.parse.mgl`) or 5
  (`studio.validation.mgl`). Read-only.
- **FR-006**: The core measurement output and the command's `result` member MUST be byte-identical for the same inputs
  (no clock, path or machine data; the envelope's revision id of the song import is per run).
- **FR-007**: A flip is reported as a property of the typicality design (song-median normalisation), not as a defect.
- **FR-008**: Offline only: zero outbound connections, 0 USD; Qt-free core.
- **FR-009**: Evidence: the two test logs and the constructed fixtures `tests/r6/critique/consistency/fixtures.json`.

### Key Entities

- **Slice key**: metric, kind, first bar, bars, track.
- **Pair comparison**: seed a, seed b, per metric {unchanged, flips}, totals, rate.
- **Repeat identity**: identical (bool), first difference.
- **Mock map stability**: mock seeds, maps differing from the first.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Repeat identity holds on 100% of fixture songs.
- **SC-002**: The flip and unchanged-slice counts equal the constructed values on 100% of constructed pairs.
- **SC-003**: Two runs give a byte-identical core measurement output and command `result`.
- **SC-004**: Mock results report label `mock` and cost 0 in every run.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(core\.r6_critique_consistency|cli\.r6_critique_consistency)"`
  passes (2 tests).

## Assumptions

- The independent critic, its localisation (median of slices of the same kind) and the MG-723/741 splitter and matcher
  are used unchanged; MG-747's guard checks the mock statements.
- Seeds vary the compile of the same MGL plan (engine choices), so local values may or may not change between seeds.
