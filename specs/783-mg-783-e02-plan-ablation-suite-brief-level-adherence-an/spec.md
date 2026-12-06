# Feature Specification: E02 plan ablation suite, brief-level adherence and off-target effects

**Feature Branch**: `feat/mg-783-812-experiment-prebuild2`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-783 (R6-053); kind experiment; cost offline. Runs the preregistered entry E02
(docs/lab/round6/experiments-r6.md#e02, frozen entry sha256
`92c294e4a4a315a945af0263a934d880081d0be526d8a8aaef236d8f3061bb28` in scripts/experiments/frozen.json) unchanged: the
full plan against three one-element ablations (flat single SECTION, the primary; THEME stripped; REGISTER off) and a
looped control, on three strata that are never pooled (S3 the 24 R6-004 songs and briefs, primary; S1 the accepted
Claude MG-286 plans; S2 the accepted Qwen MG-286 plans). Primary: brief-level form adherence of the realised song on a
notes-only segmentation, full minus flat, in S3. Evidence weight contrast; claim family C02-R1 (one member,
`E02.primary`); support predicate `holm_p < 0.05 and hl_shift(full - flat) > 0`; moves C02-R1 only.

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI with planted
effects, and a planted root holding the real E02 entry run with the slot's Release binaries on two R6-004 songs and
one seed; dry runs, never of record). The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-02/result.md remain the only open task. MG-721 (statistics helpers) is in
another slot; this feature uses only the helpers already on main (exact Wilcoxon signed-rank, Hodges-Lehmann with a
percentile bootstrap, paired TOST, Mann-Whitney AUC, sign test, Holm) and records that divergence.

## Clarifications

### Session 2026-12-06

Answered by the feature agent as reversible lead decisions (autonomous run; recommended option taken each time).

- Q: Which registry metric families does each ablated element control, so that the others count as off-target? → A: Only the normalised `baseline.*` families (unit ratio 0..1) are tested; flat controls baseline.longform and baseline.arrangement, THEME controls baseline.melody and baseline.longform, REGISTER controls baseline.arrangement and baseline.melody; every other baseline family is off-target for that element.
- Q: Which five seeds realise each S3 plan? → A: The first five seeds of the runner's seed list (the 20261203 family listed in the manifest), the same five for every arm.
- Q: In what unit and at what power is the primary MDE stated? → A: As a standardised paired effect d (mean difference over the SD of the differences) at power 0.8 for the one-sided exact Wilcoxon at alpha 0.05 and the achieved n, by the statistics package's seeded simulation; the preregistered values (d 0.55 at n = 24) sit beside it.
- Q: On which songs were the segmentation parameters fixed? → A: On the five genre fixtures tests/fixtures/mgl/genres/*.mgl (declared sections as the reference), never on the R6-004 set; the parameters are frozen in the analysis file before the run and the R6-004 dev results seen afterwards changed nothing.
- Q: Which two sections are swapped for RT-C17-1? → A: The first pair, in plan order, of sections with equal bar counts and different TYPE; only note events move (each note keeps its offset within the section), every other event stays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Does flattening the form lower brief-level form adherence? (Priority: P1)

The research lead runs E02 through the preregistered runner. For each of the 24 R6-004 songs the full plan and its
flat ablation (one SECTION spanning the song) are realised with five seeds. A notes-only segmentation, which never
reads the plan's SECTION statements or section tags, finds the realised song's segments and labels them by
recurrence; each realisation scores the share of the brief's two form targets it meets (segment count equal to the
brief's section count; segment label sequence equal to the brief's section order up to relabelling). The brief score
is the mean over the seeds. The lead reads the paired full-minus-flat result: the exact one-sided Wilcoxon raw p, the
Hodges-Lehmann shift with its percentile bootstrap 95% interval, the MDE at the achieved n and the outcome.

**Why this priority**: the primary of the only member of family C02-R1.

**Independent Test**: `research.r6_e02`.

**Acceptance Scenarios**:

1. **Given** a simulated studio whose flat realisations lose the planted section structure, **When** the analysis
   runs, **Then** the primary reports a positive Hodges-Lehmann shift, a raw p below 0.05 and outcome `support`.
2. **Given** full and flat realisations with the same segmentation, **When** the analysis runs, **Then** the shift is
   0, the raw p is 1 and the outcome is `null`.
3. **Given** flat realisations that meet the brief better than the full plan, **When** the analysis runs, **Then** the
   outcome is `contrary` with the reason naming the direction.
4. **Given** the runner refused the Wilcoxon method and activated the pre-named fallback, **When** the analysis runs,
   **Then** the primary p is the paired sign test's one-sided p and the result names the method used.

### User Story 2 - Secondaries, off-target effects and manipulation checks (Priority: P2)

The lead reads the THEME and REGISTER ablations on the same form measure (one-sided exact Wilcoxon each, step-down
within the entry); the realised-key off-target equivalence (full minus flat key satisfaction, paired TOST, margin
0.05); tempo and metre as by-construction checks; for each ablation the paired change in the normalised registry
metrics of the families the element does not control, each tested for equivalence (TOST, margin 0.05 of the 0..1
range); and the manipulation check per element (declared section count for flat, motif recurrence for THEME,
register collisions for REGISTER), reported as a check, never as support.

**Why this priority**: names each element's off-target effects; the entry's falsifier needs the manipulation checks.

**Independent Test**: `research.r6_e02`.

**Acceptance Scenarios**:

1. **Given** a planted THEME effect on the form measure and none for REGISTER, **When** the analysis runs, **Then**
   the THEME secondary reports a smaller raw p than REGISTER, each with its id, and the step-down marks only THEME.
2. **Given** a planted realised-key change under flattening larger than the margin, **When** the analysis runs, **Then**
   the key TOST is not equivalent and the change is listed as an off-target effect.
3. **Given** a song with no THEME statement, **When** the analysis runs, **Then** it is not ablatable for THEME, is
   counted per element and enters no THEME pair.
4. **Given** an ablated plan the studio refuses to compile, **When** the analysis runs, **Then** it is listed and
   dropped from that ablation's pairs, never repaired.

### User Story 3 - Recorded LLM plans and red-team checks (Priority: P3)

The lead reads the off-target secondaries in S1 (Claude plans) and S2 (Qwen plans), read through the R6-220 loader
with every plan's sha256 checked against its cell and scored against the tuning prompts' attribute sidecar (no prompt
states sections, so the form primary is not estimable there); the loop-versus-form check RT-C15-1 (separation AUC of
the repetition metrics, full against the looped control, with a bootstrap interval); and RT-C17-1 (plan-shaped section
adherence of realisations whose notes were swapped across sections with the section tags kept).

**Why this priority**: context and red-team cases; neither moves the claim.

**Independent Test**: `research.r6_e02`.

**Acceptance Scenarios**:

1. **Given** the recorded MG-286 sources are absent, **When** E02 runs, **Then** S1 and S2 are `not_estimable` with
   their coverage listed and S3 still runs.
2. **Given** a plan file whose sha256 differs from its cell, **When** the analysis runs, **Then** it is excluded and
   listed, never ablated.
3. **Given** a looped control whose repetition metrics equal the full plan's, **When** the analysis runs, **Then**
   RT-C15-1 reports a separation AUC of 0.5 and the finding as upheld.
4. **Given** the swapped-notes realisations, **When** the analysis runs, **Then** RT-C17-1 reports the pass rate of the
   plan-shaped section check on them and whether it exceeds 0.1.

### Edge Cases

- A crash or timeout of a studio call is a pre-declared technical failure: the unit is excluded and listed in
  attempts.jsonl. When the primary's paired n drops below 24 the primary is still computed on the remaining pairs and
  the MDE at the achieved n is reported; with no pair left the outcome is `not_estimable`.
- A realisation whose segmentation finds a single segment scores the count target only when the brief states one
  section.
- An element absent from a plan (no THEME, no REGISTER) leaves the ablated text identical; the plan is not ablatable
  for that element and is counted.
- A realised key that does not parse counts as not met and is listed.
- A brief whose song has no two equal-length sections of different type cannot have its notes swapped for RT-C17-1; it
  is counted as not swappable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E02 MUST run through the R6-002 runner with the frozen entry hash, reach the product only through studio
  CLI commands with JSON output (`studio snapshot`, `studio reproduce`, `studio adherence`, `studio metrics`), release
  configuration, and read recorded plans only through the R6-220 corpus loader with mgl_sha256 verified.
- **FR-002**: Ablations are mechanical rewrites of the plan text, written to the run's output folder with a sha256
  manifest (each ablated file and the analysis file) before any realisation: flat (every SECTION replaced by one
  SECTION of the total bar count with the bar-weighted mean of each section's first ENERGY value, 0.5 where a section states none; track SECTIONS lists and IN blocks removed);
  THEME stripped (THEME definitions, track THEME clauses and THEME clauses inside IN blocks removed, emptied IN blocks
  dropped); REGISTER off (track REGISTER clauses removed); looped control (the first VERSE section, else the first
  section, repeated round(total bars / its bars) times; SECTIONS lists and IN blocks removed). FOLLOW HARMONY and engine-dependency
  ablations are not run (the entry excludes them).
- **FR-003**: Notes-only segmentation, applied identically to every arm: one feature vector per bar from the realised
  notes of all voices (per-channel onset counts, log-scaled and normalised); cosine self-similarity; checkerboard
  novelty with a two-bar half-kernel; boundaries at novelty peaks at or above the mean novelty, at least two bars apart
  and from either end; segments labelled by recurrence (a segment takes the label of its most similar earlier segment
  when the cosine similarity of their mean vectors is at least 0.95). Parameters are fixed in the analysis file before
  the run, chosen on the genre fixtures tests/fixtures/mgl/genres/*.mgl only; the plan's SECTION statements and section
  tags are never read.
- **FR-004**: Primary (S3): per brief, the mean over five seeds (the first five of the runner's seed list) of the share of the two form targets met (segment count
  equal to the brief's section count; segment label sequence equal to the brief's section order, both relabelled in
  order of first appearance, brief section names compared case-insensitively without their trailing numbers); paired difference full
  minus flat over the 24 briefs; exact one-sided Wilcoxon signed-rank (full above flat) raw p as `primary.p_raw`;
  Hodges-Lehmann shift with a percentile bootstrap 95% interval (10,000 resamples, seed 20261203, briefs resampled) as
  `primary.estimate`'s companion and `primary.interval`; MDE (standardised paired effect d at power 0.8, one-sided alpha
  0.05, at the achieved n) as `primary.mde`. Fallback when the runner activates it: the paired sign test's one-sided p.
- **FR-005**: Secondaries (S3): THEME and REGISTER ablations on the same form measure, one-sided exact Wilcoxon each
  (`secondaries[i].id` "E02.theme" and "E02.register", `secondaries[i].p_raw`), Holm step-down within the entry over the two, reported as a
  rejected/kept flag only; realised-key satisfaction (notes-only realised key against the brief's key, tonic and mode)
  full minus flat with paired TOST at margin 0.05; tempo and metre of the realised song as by-construction checks;
  per ablation the paired change in each normalised registry metric (unit 0..1, `baseline.*` families) of the families
  the element does not control (flat controls baseline.longform and baseline.arrangement, THEME baseline.melody and
  baseline.longform, REGISTER baseline.arrangement and baseline.melody), paired TOST at margin 0.05 each; manipulation
  checks per element (declared section count 1 under flat by
  construction; form.motif_recurrence under THEME; arrangement.register_collisions under REGISTER) as checks.
  The seam metrics (`seam.*`) are reported descriptively per ablation (paired mean difference, no test).
- **FR-006**: S1 and S2: unit = MG-286 prompt (mean over the accepted plans of that prompt containing the element), each
  plan realised with its cell seed and scored against the tuning prompt's sidecar attributes; carries the off-target
  secondaries (key TOST where the prompt states a key, registry-metric TOSTs) per ablation with its own n; the form
  primary is not estimable there (no prompt states sections). Claude and Qwen tables are never pooled.
- **FR-007**: Red-team cases: RT-C15-1 separation AUC (the larger of AUC and 1 - AUC) of each repetition metric
  (form.repeated_block_coverage, form.self_similarity_mean, form.motif_recurrence), full against looped, over the S3
  briefs with a percentile bootstrap 95% interval; upheld when every separation is at most 0.6. RT-C17-1: per S3 brief
  with two equal-length sections of different type, the full realisation's notes of the first such pair (plan order)
  swapped (each note keeps its offset within its section) (all
  other events, tempo, metre and markers kept), scored by the plan-shaped section check of `studio adherence
  --plan --score`; upheld when the pass rate exceeds 0.1.
- **FR-008**: Outcome: `support` when the primary raw p < 0.05 and the Hodges-Lehmann shift > 0 (the runner and R6-090
  apply the family adjustment; the entry's family has one member); `contrary` when flat is above full (the opposite
  one-sided p < 0.05 and a negative shift, named in the reason only); `null` otherwise; `not_estimable` when no S3 pair
  is left. The outcome follows the primary only; off-target changes outside the margin (key or
  metric TOST not equivalent) are listed as off-target effects in the result and result.md, never hidden. The result never records an adjusted p and carries a p only at `primary.p_raw` and `secondaries[i].p_raw`.
- **FR-009**: Evidence under docs/lab/engineering/rounds/round6/results/E-02/: result.md, ablations.json (manifest of
  ablated files with sha256, not-ablatable and uncompilable lists), realisations.json (one row per brief, arm and
  seed: segmentation, scores, realised key), pairs.json (per stratum and ablation: per-unit values and the paired
  tests), offtarget.json (key and metric equivalence rows) and redteam.json; excluded units in attempts.jsonl through
  the runner. Exit codes follow the R6-061 table only; offline: zero provider calls, zero outbound connections, 0 USD;
  evidence holds no credential or home-directory path.

### Key Entities

- **Ablation record**: unit, arm (full | flat | theme | register | looped), file, sha256, status (ablated |
  not_ablatable | uncompilable).
- **Realisation row**: stratum, unit, arm, seed, segments (bar starts), labels, count_ok, order_ok, score, realised key,
  key_met.
- **Pair table**: stratum, ablation, units, per-unit full and ablated values, Wilcoxon or TOST row (raw values only).
- **Red-team row**: case, statistic, interval, threshold, upheld.

## Success Criteria *(mandatory)*

- **SC-001**: A planted flat effect ends `support` with a positive shift; identical arms end `null`; a reversed effect
  ends `contrary`.
- **SC-002**: Every ablated file's sha256 is in the manifest before its first realisation; every not-ablatable and
  uncompilable plan is listed.
- **SC-003**: The result passes the runner's validation (one p in the primary, every secondary p with an id, no
  adjusted value) and 0 provider or network contacts occur.
- **SC-004**: `research.r6_e02` passes.

## Assumptions

- The entry names the segmentation script scripts/r6/e02/segment_notes.py; the folder is now scripts/experiments/ and
  the round plan names scripts/experiments/e02/analysis.py, which holds the segmentation (owner 2026-12-05: few,
  readable Python files). Method note.
- The entry names `studio reproduce` for realisation; it prints the SMF hash but writes no file, so realisations come
  from `studio snapshot` with the same plan and seed (equal SMF sha256); `studio reproduce` is the compile check of
  ablated plans. Method note.
- The entry names `studio analyze`; the per-metric values come from `studio metrics` (the same registry, mean over the
  seeds). Method note.
- No product change: mg_core stays Qt-free; no Python outside scripts/experiments/ and its test.
