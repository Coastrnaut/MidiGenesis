# Feature Specification: Seed-aware comparison reports and per-leap response report (MG-2630)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2630 (R8-357; unit R-IDEA-7754; covered unit CX013-0003), a rule-8 addition to the passed MG-667
registry-wide metric report engine and seed variance, started under owner decisions 311 and 323. AC-1: all comparison
reports show sample size, seed spread and interval, not just one registry endpoint (residual after MG-667). AC-2:
per-leap qualified positions and coverage; oracle: a planted all-step song reports undefined, not 0; a late response is
counted per rule. Offline only, zero outbound connections, 0 USD.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How is the interval of the difference of means computed? → A: Percentile bootstrap with the MG-667 settings (seed
  20261203, 10,000 resamples, quantile type 7, 95%); each resample draws side A's known values with replacement, then
  side B's, from one generator, and takes mean(B) - mean(A). The sides are independent samples (no pairing by seed).
- Q: Which seeds does each side use? → A: Seeds 1..N on both sides, the same as MG-667; a different seed range per side
  is out of scope.
- Q: What does the per-leap report read? → A: The song envelope that other studio analyze commands read (`--input FILE`
  or `--project`/`--branch`), the same melody line as the registered metrics; positions are 1-based bar and beat from the
  song's time map, plus the 0-based note index in that line.
- Q: Is the per-leap list bounded? → A: At most 4,096 leaps are listed (in order); the rule summaries always count every
  leap, and the result says how many were left out of the list (`leaps_listed`, `leaps_total`).
- Q: What is the sample statement called in each report? → A: A `sample` object with `per_side` (array of counts),
  `seed_spread` (boolean), `interval` (boolean) and `note`; in MG-502 it is a separate accessor outside the comparison's
  JSON and fingerprint.

### Session 2026-12-23

- Q: What does a rule report when the song has leaps but none qualifies (for gap fill, the only leap is the last move)? → A: Coverage 0 (measured) and share null with its metric's reason (FR-009); repair from the independent reader (reader acac, 2026-12-23, requirements.md #6).

## Background

MG-667 gave one registry-wide metric report engine and a seed-variance summary of one generator spec
(`studio analyze seeds`): per metric, how many seeds gave a value, the mean, the spread and an interval. The reports that
compare two pieces of music do not use it. They put one value of each side next to the other ("one registry endpoint"
per side), so a reader cannot tell a real difference from the spread one spec shows across its own seeds, and nothing
in the report says that only one sample per side was measured.

Two registered metrics judge how a melody answers a leap: `melody.leap_recovery` (the next interval is a step in the
opposite direction) and `interval.gap_fill` (within the next one to three intervals the opposite motion fills at least
half of the leap). Each reports only a share. Nobody can see which leaps were counted, which ones each rule could judge
at all, or whether a leap was answered at once or later. MG-3527 already makes both metrics unknown when the melody has
no leap; this feature keeps that and shows it in the per-leap report too.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare two generator specs with sample size, spread and interval (Priority: P1)

An experiment runner compares two MGL plans (for example a plan before and after an edit). They ask for a seed-aware
comparison over N seeds. For every registered metric the report gives, for each side, the number of seeds with a known
value, the mean, the sample standard deviation and the interval of the mean, and the difference of the two means with
its own interval. A metric unknown on one side has no difference.

**Why this priority**: AC-1; without the spread and the sample size a difference between two plans cannot be told apart
from seed noise.

**Independent Test**: realise two planted plans with seeds 1..N, compare; check counts, means, spreads and intervals
against hand-computed values and check the bytes repeat.

**Acceptance Scenarios**:

1. **Given** two valid MGL plans and N = 5, **When** the seed-aware comparison runs twice, **Then** both results are
   byte-identical and list every registered metric once, in registry order, each with the sample size of each side
   (known and unknown seed counts), mean, standard deviation, interval low and high per side, and the difference of means
   with its interval.
2. **Given** hand-computed known values per side (side A 1,2,3,4,5 and side B 2,3,4,5,6), **When** the comparison is
   computed, **Then** the means are 3 and 4, the difference is 1, both standard deviations are sqrt(2.5), and every
   interval is identical on every run.
3. **Given** a metric unknown for every seed of one side, **When** the comparison is computed, **Then** that side's
   statistics and the difference are absent (null) and labelled unknown, never 0.
4. **Given** a metric with only one known seed on a side, **When** the comparison is computed, **Then** that side's mean
   is shown, its spread and interval are absent, and the difference interval is absent (a spread needs two values).
5. **Given** the existing single-spec `studio analyze seeds` without a second plan, **When** it runs, **Then** its output
   is byte-identical to MG-667's (old route).

---

### User Story 2 - Single-sample comparison reports say so (Priority: P1)

Some comparison reports compare one stored version against another (the MCP `evaluate.compare` tool, the role tool
`evaluate_compare` of the durable critique, and the candidate metric comparison of MG-502). They have exactly one realisation per side. Each of them now carries a sample statement:
one sample per side, no seed spread and no interval (both marked absent; no number is invented, never 0), and a note naming the seed-aware comparison as the
way to get them.

**Why this priority**: AC-1 says "all comparison reports"; a single-sample report must not look like a measured
difference with no uncertainty.

**Independent Test**: run each listed report on planted versions; each result has the sample statement with size 1,
seed spread and interval marked absent; the rest of the result is unchanged.

**Acceptance Scenarios**:

1. **Given** two versions in a planted project, **When** `evaluate.compare` runs, **Then** its result has a `sample`
   object with one sample per side, seed spread marked absent, interval marked absent and the note, and every earlier field is unchanged.
2. **Given** a candidate metric comparison, **When** it is computed, **Then** its sample statement says one sample per
   column, and its fingerprint and earlier JSON stay as they were (the statement is kept apart).
3. **Given** the seed-aware comparison of User Story 1, **When** it runs, **Then** its sample statement gives N per side
   and the spread and interval fields are filled where at least two values are known.

---

### User Story 3 - Per-leap response report (Priority: P2)

A person or agent looks at how a melody answers its leaps. The per-leap report lists every leap of the melody line (a
move of a fourth or more) with its position (note index, bar and beat), its size and direction, and for each of the two
rules (immediate recovery and gap fill) whether the leap qualifies for that rule, whether it was answered, and at which
step (1 = at once, 2 or 3 = late). Per rule it gives coverage (qualified leaps of all leaps), answered of qualified, and
the share; the share equals the registered metric's value.

**Why this priority**: AC-2; the shares alone hide which leaps were judged and how.

**Independent Test**: planted melodies with known leaps, an all-step melody and a melody whose last note is a leap.

**Acceptance Scenarios**:

1. **Given** a planted melody where every move is a step, **When** the per-leap report is computed, **Then** it lists no
   leap, and for both rules coverage and share are undefined (null with the reason "no leaps"), never 0, matching the
   unknown registered metrics.
2. **Given** a melody with a leap answered by a step back at once, a leap filled only at the third following interval,
   and a leap that is the last move of the melody, **When** the report is computed, **Then** the first leap is answered
   at step 1 under immediate recovery and at step 2 under gap fill (a step of at most 2 semitones never fills half of a
   leap of a fourth or more, so no leap is answered at step 1 under both rules; implementation note 2026-12-22), the
   second is not answered under immediate recovery and answered late (step 3) under gap fill, and the last leap
   qualifies for immediate recovery (counted unanswered, as the metric counts it) but not for gap fill (no following
   interval).
3. **Given** any fixture song, **When** the report is computed, **Then** each rule's answered-of-qualified share equals
   that rule's registered metric value exactly, and the late count per rule is shown separately from the at-once count.
4. **Given** a melody with four notes (three intervals), **When** the report is computed, **Then** the immediate-recovery
   rule is unknown with `melody.leap_recovery`'s reason (melody shorter than five notes) while gap fill is judged as its
   metric judges it; **Given** no melody line, **Then** both rules are unknown with the melody source reason; never 0.

### Edge Cases

- N outside 1..100, a missing or unreadable second plan, or a second plan that is not MGL: the same usage, I/O and
  validation codes as `studio analyze seeds`; nothing partial is printed.
- The same plan given on both sides: every difference is 0 with a finite interval; this is a valid result.
- Seeds are the same numbers on both sides, but the two sides are treated as independent samples (no pairing).
- Non-finite values never appear; a value that cannot be computed is unknown.
- A leap of exactly a fourth (5 semitones) is a leap for both rules; repeated notes (interval 0) are moves of size 0.
- A song with no melody track: the per-leap report is unknown with the melody source reason.
- The only leap is the last move: immediate recovery has coverage 1 and share 0 (a measured 0: one leap, unanswered);
  gap fill has coverage 0 (a measured 0) and share null with `interval.gap_fill`'s reason, as that metric is unknown.
- More than 4,096 leaps: the list stops at 4,096, the summaries still count every leap and the result names the total.
- Mock providers and real providers are never involved: every report is computed from stored notes, offline.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer a seed-aware comparison of two generator specs over seeds 1..N (1 <= N <= 100) that,
  for every registered metric in registry order, reports per side the known and unknown seed counts, mean, sample
  standard deviation and percentile bootstrap interval of the mean (MG-667 settings), and the difference of means
  (B minus A) with a percentile bootstrap interval of the difference (independent resampling of each side, see
  Clarifications), from known values only.
- **FR-002**: Absent statistics MUST be null and labelled unknown; an unknown value MUST never be shown or aggregated as 0.
- **FR-003**: The comparison MUST be deterministic: the same inputs give the same numbers and the same bytes.
- **FR-004**: The comparison MUST be reachable through the studio command family as its own row `studio analyze seeds-compare
  --spec A --against B --n N`; the MG-667 row `studio analyze seeds` MUST stay exactly as it is (byte-identical output,
  unchanged parameter and result schemas).
- **FR-005**: Every listed comparison report (seed-aware comparison, MCP `evaluate.compare`, the durable-critique role tool
  `evaluate_compare`, the MG-502 candidate metric
  comparison) MUST carry a sample statement: samples per side, whether a seed spread and an interval are present, and a
  note; single-sample reports MUST give size 1 with seed spread and interval marked absent and name the seed-aware comparison.
- **FR-006**: Adding the sample statement MUST NOT change any earlier field of those reports; the MG-502 fingerprint and
  JSON MUST stay as they are (the statement is kept apart, as MG-1385 did for section values).
- **FR-007**: The system MUST offer a per-leap response report of a song's melody line listing every leap (absolute
  interval of 5 semitones or more) with note index, bar, beat, size and direction, and for each rule (`melody.leap_recovery`,
  `interval.gap_fill`) qualified yes/no, answered yes/no and the answering step (1..3, or none). Qualified for immediate
  recovery means every leap (the metric's denominator); qualified for gap fill means a leap followed by at least one
  interval.
- **FR-008**: Per rule the report MUST give leaps, qualified, coverage (qualified / leaps), answered, answered at once,
  answered late (step 2 or 3) and the share (answered / qualified); the share MUST equal the registered metric's value.
  Immediate recovery answers only at step 1, so its late count is always 0; gap fill answers at step 1, 2 or 3.
- **FR-009**: With no leap, coverage and share MUST be undefined (null with the reason "no leaps"), never 0. A rule MUST
  be unknown, with its registered metric's reason, exactly when that metric is unknown because the melody line is missing
  or too short; the other rule is still reported. A rule with leaps but no qualified leap has coverage 0 (measured) and
  share null with its metric's reason.
- **FR-010**: The per-leap report MUST be reachable as `studio analyze leaps` on a song input (`--input FILE` or `--project`), read-only,
  listing at most 4,096 leaps with `leaps_listed` and `leaps_total`.
- **FR-011**: Every report MUST stay offline: no provider call, zero outbound connections, nothing written, 0 USD; results
  carry the label `diagnostic, not quality` and no personal path (file name and sha256 only).
- **FR-012**: The registry report engine stays the only registry-wide evaluation path (MG-667 scan still passes).

### Key Entities

- **Seed comparison**: two spec identities, seeds, per-side realisation hashes, bootstrap settings, one row per metric
  (per-side statistics, difference and its interval).
- **Sample statement**: samples per side, spread present, interval present, note.
- **Leap response**: one leap with position, size, direction and its per-rule judgement.
- **Rule summary**: per rule leaps, qualified, coverage, answered at once, answered late, share or undefined.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Two runs of the seed-aware comparison on fixture plans give 0 differing bytes, and the result lists exactly
  as many metric rows as there are registered metrics.
- **SC-002**: 0 unknown values are rendered as 0 in any listed comparison report or in the per-leap report.
- **SC-003**: 4 of 4 listed comparison reports carry the sample statement; 0 earlier fields of them change.
- **SC-004**: On every metric reference fixture song, both rules' shares in the per-leap report equal the registered
  metric values (0 differences).
- **SC-005**: The planted all-step melody reports both rules undefined; the planted late-fill melody counts its late
  answer under gap fill and not under immediate recovery.
- **SC-006**: The MG-667 tests and goldens pass unchanged.

## Traceability

- AC-1 → User Stories 1 and 2, FR-001..FR-006, SC-001..SC-003. AC-2 → User Story 3, FR-007..FR-010, SC-004, SC-005.
  Old route → FR-004, FR-006, SC-006.

## Assumptions

- "All comparison reports" means the reports that compare metric values between two pieces of music and exist today:
  the MCP `evaluate.compare` tool, the durable-critique role tool `evaluate_compare` and the MG-502 candidate
  metric comparison, plus the new seed-aware comparison. Other
  comparisons (file diff, branch diff, bundle checks) compare identities, not metric values, and are out of scope.
- Showing the sample statement in the studio compare panel (src/gui) belongs to the studio window slot and is a split.
- The leap threshold is the one both registered metrics already use (an absolute interval of 5 semitones or more); the
  rules are not changed.
- CX013-0003 is marked covered: MG-3527 already makes both metrics unknown without leaps; this feature adds the per-leap
  view and keeps that behaviour.
