# Feature Specification: E42 brief-paraphrase robustness of the offline parser

**Feature Branch**: `feat/mg-783-812-experiment-prebuild2`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-799 (R6-144); kind experiment; cost offline. Runs the preregistered entry E42
(docs/lab/round6/experiments-r6.md#e42, entry sha256
`0d8db23f325031ccc532440779596767c807b8d7b30eee97828a2a0933acf883`) unchanged: the 24 R6-004 briefs and their 240
frozen meaning-preserving paraphrases (MG-713 set, tests/r6/metamorphic/briefs/) through the offline prose parser on
the plan path (the MG-716 harness path); the mock arm runs only as a labelled pipeline check. Informs C01-R1, C01-R3
and C03-R3; evidence weight check, no claim family, moves no claim reason.

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI whose parser
honours the frozen targets, with planted parser defects, and a planted root holding the real E42 entry run with the
slot's Release binaries on two briefs; dry runs, never of record). The registered run on the R6-230 evidence build
and its result docs/lab/engineering/rounds/round6/results/E-42/result.md remain the only open task.

## Clarifications

### Session 2026-12-06

Answered by the feature agent as reversible lead decisions (autonomous run; recommended option taken each time).

- Q: Which fields does "every field agreement >= 0.90" in the support predicate cover? → A: The five explicit fields of the primary (tempo, metre, key, length, section count); genre and section names are secondaries (genre explains part of the X2 genre misses but is not an explicit target of every brief).
- Q: Which input song does each plan run use? → A: The MG-716 harness song (tests/fixtures/r6/main/songs/main-01.mgl) for every text, so the measured path equals the R6-142 harness; a prose-only brief restores nothing from the song (the harness asserts it).
- Q: How is a parse failure scored? → A: As disagreement on every field for that pair (intention to treat), and counted in the parse-failure rate; only crashes and timeouts are excluded.
- Q: What decides `null` versus `contrary` for a check entry? → A: `contrary` per the falsifier (upper bound below 0.90 or any explicit field below 0.90); `null` when the interval contains 0.90 and every field is at least 0.90 (the entry's "not distinguishable from 0.90").
- Q: Does this feature contact a provider? → A: No. Offline parser plus the mock pipeline check only; zero outbound connections, 0 USD; a live model arm is an optional extension outside this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Explicit-field agreement under paraphrase (Priority: P1)

The research lead runs E42 through the preregistered runner. Each original brief and each of its 10 paraphrases goes
through the offline plan path (`studio song create` with a prose-only brief, the MG-716 harness path); the plan's
explicit fields are read and every paraphrase is compared with its original. The lead reads the explicit-field
agreement rate (tempo, metre, key, length and section count all equal to the original's) with its brief-cluster
bootstrap 95% interval and the check verdict against the frozen threshold 0.90.

**Why this priority**: the primary metric and the check verdict.

**Independent Test**: `research.r6_e42`.

**Acceptance Scenarios**:

1. **Given** a parser that extracts every field identically from every paraphrase, **When** the analysis runs,
   **Then** agreement is 1.0, the interval's lower bound is at least 0.90, every field agrees and the outcome is
   `support`.
2. **Given** a parser that ignores one paraphrase template's tempo form on many briefs (agreement well below 0.90),
   **When** the analysis runs, **Then** the interval's upper bound is below 0.90 or the tempo field is below 0.90,
   and the outcome is `contrary` naming the failing field and template class.
3. **Given** agreement whose interval straddles 0.90 with every field at or above 0.90, **When** the analysis runs,
   **Then** the outcome is `null` (not distinguishable from the threshold), reported with the interval.
4. **Given** the paraphrase set differs from its frozen manifest, **When** E42 runs, **Then** no brief is run and the
   outcome is `not_estimable` naming the changed files.

### User Story 2 - Per-field, per-class, silent defaults and the mock pipeline check (Priority: P2)

The research lead reads per-field agreement (genre included), per paraphrase-class agreement, the silent-default rate
(a stated field the plan filled with the neutral default instead of the brief's value), the parse-failure rate, and
the mock pipeline check, which is labelled `mock` and never analysed.

**Independent Test**: `research.r6_e42`.

**Acceptance Scenarios**:

1. **Given** the results, **When** the analysis runs, **Then** each of the six fields (tempo, metre, key, length,
   section count, genre) has an agreement rate with a brief-cluster bootstrap 95% interval, and each template class
   present in the set has its agreement rate and interval.
2. **Given** a paraphrase whose stated tempo fell back to the default probe's value with no announcement, **When** the
   analysis runs, **Then** it is counted as a silent default for tempo.
3. **Given** the mock pipeline check ran, **When** the analysis runs, **Then** its rows carry label `mock` and
   `is_model_result: false`, are kept apart, and never enter any rate.

### Edge Cases

- A parse failure (the plan step refuses a text with a non-crash exit) counts as disagreement on every field for that
  pair (intention to treat) and in the parse-failure rate; it is never dropped.
- A crash or timeout is a pre-declared technical failure: the pair (or, for an original, its 10 pairs) is excluded,
  counted and listed; rates use the remaining pairs and state their n; a brief with no remaining pair leaves the
  bootstrap.
- A paraphrase set file whose sha256 differs from the frozen manifest stops the run before any studio call.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E42 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output (`studio song create`; for the mock check `studio consent record` and `studio
  budget set` on a workspace made by the runner's documented import), release configuration.
- **FR-002**: Units: 24 briefs x 10 paraphrases = 240 pairs (original, paraphrase); the paraphrase set is read from
  tests/r6/metamorphic/briefs/ and each file's sha256 (LF bytes) MUST equal tests/r6/metamorphic/briefs/manifest.json.
- **FR-003**: Each text (original, paraphrase and the neutral probe "A song.") is one prose-only brief through `studio
  song create --brief F --until generate --seed 20261203 --input tests/fixtures/r6/main/songs/main-01.mgl
  --plan-out P` (the MG-716 path); the fields tempo, metre, key, length (bars), section count, section names and genre
  are read as the MG-716 harness reads them (plan TEMPO/METER/KEY/SECTION lines; genre from `result.genre.used`).
- **FR-004**: Pair agreement: a pair agrees when tempo, metre, key (pitch class and mode), length (within one bar) and
  section count all equal the original's (the MG-716 comparison). Brief score = mean agreement over its pairs.
  Primary: explicit-field agreement rate = mean of the observed pair values (equal to the mean of the brief scores when
  every brief keeps its 10 pairs), with a brief-cluster percentile bootstrap 95% interval (10,000 resamples, seed
  20261203; briefs resampled with replacement, then pairs within each drawn brief; statistic: mean of the drawn pair
  values).
- **FR-005**: Secondaries: per-field agreement for the five fields and genre; per template-class agreement (classes as
  tagged in the set); silent-default rate per field (stated fields only; the MG-716 target check); parse-failure rate;
  each with a brief-cluster bootstrap 95% interval, descriptively.
- **FR-006**: Check rule (frozen threshold 0.90): `support` when the interval's lower bound is at least 0.90 and each
  of the five explicit fields' agreement is at least 0.90; `contrary` when the upper bound is below 0.90 or any of the
  five fields is below 0.90 (failing fields and classes named); `null` otherwise (not distinguishable from 0.90).
  `not_estimable` when the paraphrase set differs from its manifest, the probe fails, or no pair is observed. `not_run`
  (wrong build, entry hash mismatch) is a blocker, never a result.
- **FR-007**: Mock pipeline check: brief main-01 (original and its first paraphrase) through `--provider mock:<script>`
  whose authored reply equals the offline plan of the same text; rows labelled `mock`, `is_model_result: false`, never
  in any rate.
- **FR-008**: Evidence: result.md, pairs.json (one row per pair and arm) and agreement.json (per field, per class)
  under docs/lab/engineering/rounds/round6/results/E-42/.
- **FR-009**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: no provider, no
  network, 0 USD; evidence holds no credential or home-directory path.

### Key Entities

- **Pair row**: id, brief, arm (offline | mock), label, is_model_result, classes, parse_failure, agree, fields
  {field: verdict, target_check}.
- **Agreement table**: field or class -> rate, interval, pairs, briefs.

## Success Criteria *(mandatory)*

- **SC-001**: All 240 pairs are run or listed as excluded with a reason.
- **SC-002**: A planted defect on one template's tempo form is reported as tempo disagreement on exactly the affected
  pairs and ends `contrary` when it pushes tempo agreement below 0.90.
- **SC-003**: 0 provider or network contacts; 100% of mock rows labelled `mock`.
- **SC-004**: `research.r6_e42` passes.

## Assumptions

- The measured path is the MG-716 harness path (`studio song create --until generate` with `--plan-out`, since
  `--until plan` prints no field values), as R6-142 specifies; the entry names "`studio song create --until plan`".
  Reported as a method note.
- The entry says the paraphrase manifest hash is "in this entry"; the entry text carries no hash. The frozen manifest
  committed by MG-713 (tests/r6/metamorphic/briefs/manifest.json) is the pin. Method note.
- The set's paraphrases are tagged with three Bhagat and Hovy classes (synonym substitution, filler insertion, change
  of voice); the entry lists six class names, which MG-713's README maps onto these tags. Per-class agreement is
  reported for the tags present. Method note.
- The fallback method (t interval on the 24 brief means) is used only if the runner refuses the cluster bootstrap; a
  check entry has no method gate, so the bootstrap is used.
- No product change: mg_core stays Qt-free.
