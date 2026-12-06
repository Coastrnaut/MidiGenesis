# Feature Specification: E03 X3b parameter adherence

**Feature Branch**: `feat/mg-866-e03`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-784 (R6-054), theme T7 (Plan-field realisation and seams); kind experiment; cost offline. Runs the
preregistered entry E03 (docs/lab/round6/experiments-r6.md#e03, entry sha256
`af5c7f5c92d806ceb0d8f7f033147dfd9f18c5c483f91d9f88ad538deec1a14b`) unchanged and records its outcome. Evidence
weight contrast; claim family C16-R1; moves C16-R1 (informs C03-R2, C16-R3, C17-R4).

## Divergence note

Pre-built before MG-769 (CLAUDE.md schedule rule 1); pass needs the frozen-build run after MG-769. Specify..implement
and converge ran, and the named test `research.r6_e03` passes on development fixtures only: a simulated studio CLI with
planted outcomes, and a bounded dry run of the real E03 entry through the R6-002 runner on a planted root with the
slot's Release binaries (never of record). The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-03/result.md remain the one open task. The R6-004 holdout is never read.

## Why

The paper (C16) says the settable song parameters act on the music. Research found dead zones and silently ignored
values (C03-R2); MG-653 and MG-673 changed the product so that density, drum energy and velocity, swing and TENSION
act. E03 asks whether each parameter moves its measured counterpart monotonically over the tested range, including
fractional values, on the 24 frozen R6-004 songs.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Is the grid fixed? → A: Yes, fixed in E03: 11 levels per parameter, 24 songs, 3 seeds; interaction arm 3 x 3.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; no LLM data is used (the songs are the frozen R6-004 MGL plans); no resend, no provider switch.
- Q: When does a parameter "act against its name" (contrary)? → A: (lead decision, reversible) when its median per-song
  rho over the 24 songs is below 0; contrary takes precedence over null.
- Q: What is a dead zone and how does it enter the outcome? → A: (lead decision, reversible) two adjacent grid levels of
  one parameter whose realised MIDI files are byte-identical for the same song and seed. The falsifier says "any dead
  zone remains", so any dead zone blocks `support` (outcome `null` unless contrary holds); RT-C16-2 is upheld for a
  parameter when its dead-zone share exceeds 0.25.
- Q: How are the secondary permutation tests adjusted, given the preregistration's "Holm within the entry"? → A: The
  runner records raw p only (MG-709 refuses adjusted values in a result), so each secondary raw p is recorded with an id
  and Holm over them runs in R6-090 with the rest; this is listed as a preregistration mismatch.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each parameter's adherence is measured and decided (Priority: P1)

The agent runs E03 through the preregistered runner. For each of the five parameters (density, energy, swing,
velocity, TENSION), each of the 24 songs, each of 11 grid levels (fractional values included) and 3 seeds of the
20261203 family, the song is realised offline with the parameter set to that level, and the measured counterpart is
read from the realised MIDI. Per song and parameter the rank correlation between set and measured value over its 33
points is the unit value.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e03` (simulated studio CLI with planted responses).

**Acceptance Scenarios**:

1. **Given** realisations in which every parameter moves its measured counterpart strictly with the set value on every
   song, **When** the analysis runs, **Then** every per-song rank correlation is 1, the entry p (the largest of the five
   per-parameter one-sided p values against 0.9) is below 0.05, every median is above 0.9 and the outcome is `support`.
2. **Given** one parameter whose measured value does not follow the set value (no rank relation), **When** the analysis
   runs, **Then** that parameter is named as weakly controlled, the entry p is not below 0.05 and the outcome is `null`
   with the MDE stated.
3. **Given** one parameter whose measured value falls as the set value rises on most songs, **When** the analysis runs,
   **Then** the parameter is named as acting against its name and the outcome is `contrary`.
4. **Given** two adjacent grid levels that give byte-identical output for some song and seed, **When** the analysis
   runs, **Then** the dead zone is listed (parameter, song, seed, levels) and, as the entry's falsifier states, the
   outcome cannot be `support`.
5. **Given** a build or realisation that does not produce the song (no export command, a crash, a timeout, a refused
   edit), **When** E03 runs, **Then** the outcome is `not_estimable` with its reason and one coverage row per
   unobserved cell; nothing is contacted.

### User Story 2 - Secondary descriptions are reported (Priority: P2)

Beside the primary, the result reports per parameter the median rank correlation with its percentile bootstrap
interval over songs, the permutation test of no relation (rank correlation 0), the dead-zone share (adjacent levels with
identical output), the share of parameter changes with no effect, the red-team case RT-C16-2 verdict (dead-zone share
above 0.25 upheld) and the TENSION x ENERGY interaction coefficient from a 3x3 arm.

**Why this priority**: the preregistration names them; they do not decide the outcome.

**Independent Test**: `research.r6_e03`.

**Acceptance Scenarios**:

1. **Given** a planted interaction (the measured value under both TENSION and ENERGY high exceeds the sum of their
   separate effects), **When** the analysis runs, **Then** the interaction coefficient is positive.
2. **Given** dead zones on more than a quarter of one parameter's adjacent level pairs, **When** the analysis runs,
   **Then** RT-C16-2 is reported upheld for that parameter.

### Edge Cases

- A crash (exit code recorded) or a timeout is a pre-declared technical failure: excluded, counted and listed in the
  attempt log; its cell is not observed and the outcome is `not_estimable` (no exclusion by metric value).
- A song with no carrier for a parameter (for example no drum track for velocity, no swing engine for swing) receives
  one probe track carrying the parameter; this is stated in the result.
- A per-song rank correlation that is undefined (constant measured value over all 33 points) counts as 0, the value of
  no relation, and is listed.
- Ties in the measured value are ranked with average ranks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E03 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  `midigenesis_ws studio` commands with JSON output (realisation by `studio export --format mid --seed`).
- **FR-002**: Grid: per parameter 11 levels including fractional values, 24 songs (R6-004 main set), 3 seeds of the
  20261203 family: 5 x 24 x 11 x 3 = 3960 realisations; interaction arm TENSION x ENERGY 3 x 3 levels x 24 songs x 3
  seeds = 648 realisations.
- **FR-003**: Primary: per parameter the per-song Spearman rho between set and measured value over its 33 points; per
  parameter a one-sided exact Wilcoxon signed-rank test of (rho - 0.9) over the 24 songs (H1 above 0.9); the entry's
  one raw p is the largest of the five (intersection-union). The estimate is the smallest of the five per-parameter
  median rho values; its interval is the percentile bootstrap interval (songs resampled) of that parameter's median.
- **FR-004**: Outcome: `support` when the entry p is below 0.05, every parameter's median rho is above 0.9 and no dead
  zone is found; `contrary` when a parameter acts against its name (median rho below 0); `null` otherwise, naming the
  weakly controlled parameters, the dead zones and the MDE; `not_estimable` when a cell is not observed. The runner
  records raw p only; Holm runs once in R6-090.
- **FR-005**: Secondaries: per parameter median rho with its percentile bootstrap interval, the permutation test of
  rho = 0 (raw p with an id), the Wilcoxon p (raw, with an id), dead zones, share of no-effect changes, RT-C16-2 verdict,
  and the interaction coefficient (median over songs with a percentile bootstrap interval, no p).
- **FR-006**: The pre-named fallback (sign test of rho above 0.9 per parameter, intersection-union) is used only when
  the runner activates it because a registered method is not validated.
- **FR-007**: Only pre-declared technical failures are excluded; each is counted and listed.
- **FR-008**: The per-song table (parameter, song, rho, dead zones) is written as per-song.json beside the result;
  on the run of record both live in docs/lab/engineering/rounds/round6/results/E-03/ (result.md, per-song.json).
- **FR-009**: No provider, no network, 0 USD; the R6-004 holdout is never read.

### Key Entities

- **Cell**: parameter, level, song, seed, realisation status, output hash, measured value.
- **Unit**: parameter x song, with its 33 points and its rho.
- **E03 result**: outcome, primary (entry p, estimate, interval, MDE), secondaries, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every cell of the grid and of the interaction arm is observed or listed in the coverage table.
- **SC-002**: 100% of planted weak, contrary and dead-zone responses lead to the outcomes of User Story 1.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e03` passes.

## Assumptions

- The parameters are set by editing the song's plan (MGL), one parameter at a time, everything else unchanged; the
  measured counterparts are read from the realised MIDI. The plan edits and measures are an adapter checked on the
  frozen build (a difference there is a deviation), fixed in plan.md.
- MG-653 (drum velocity parameter, energy dead zones) and MG-673 (TENSION realisation) are on main.
- Statistics come from scripts/experiments/stats.py (MG-721).

## Notes: ledger scope vs the E03 preregistration (docs/lab/round6/ is research-owned and was not edited)

1. E03 "Holm within the entry" for the secondary permutation tests: the runner records raw p only (MG-709 refuses an
   adjusted value in a result), so each secondary raw p carries an id and Holm runs once in R6-090.
2. E03 "shuffled pairing of set and measured values (permutation null of rho = 0)": implemented as the validated
   sign-flip `permutation_test` on the per-song rho (the shuffled-pairing null makes rho symmetric about 0).
3. E03 does not say how a parameter is set or measured: the adapter of contracts/e03-analysis.md fixes it (plan edits;
   probe tracks for swing in every song and for drum velocity in the 7 songs without a drum track).
4. E03's support predicate names `holm_p` and an intersection-union p; the current MG-709 freeze lint would refuse that
   wording for a new entry ("names 2 p-values"). E03 is a recorded entry and is never re-judged; the outcome is decided
   on the raw entry p (runner rule) and Holm is applied in R6-090.
5. The ledger acceptance asks for "the raw p of an inferential primary"; E03's primary is the intersection-union p (the
   largest of five raw p values), recorded as `primary.p_raw`, the five components as secondaries with ids.
6. Development observation (not of record, main Release build 2026-12-06): section ENERGY realised through `studio
   export` leaves note velocities unchanged from 0.0 to 0.5 and changes the output only at 0.6, 0.7 and 0.9 on main-01
   (byte-identical pairs, i.e. dead zones; mean velocity falls at 0.9); the bounded dry run gives energy rho -0.70
   (main-01) and an undefined rho (main-10), so the dev dry run ends `contrary`. Density, swing, drum velocity and
   TENSION give rho 1.0 on both songs. Unless the energy path changes before MG-769, the run of record is expected to
   report energy as acting against its name or weakly controlled.
