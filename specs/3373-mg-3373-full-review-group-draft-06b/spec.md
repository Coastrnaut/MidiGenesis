# Feature Specification: MG-3373 Comparison verdict undefined with reason and effective n, never a tie

**Feature Branch**: `feat/spec-ahead-9`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-06b (owner decision 297, group R7-G098). Its six acceptance criteria share one wording:
"verdict undefined with reason and effective n, never a tie". Source asks: CX003-0003, CX007-0141, CX007-0235, CX008-0096,
codex-wave-009:101 and CX015-0133. Register row b_id codex-wave-010:44 (fits).

## Background: what exists on main

- The experiment statistics port (`studio stats paired`, `studio stats association`) gives the same numbers as the research
  statistics script, by design. When every paired difference is zero, the signed-rank test reports 0 usable pairs and p 1.
  That is right for the script, but a reader sees "p 1" and takes it for a measured tie.
- Kendall's tau-b gives no number when one side does not vary. The ranking objective-conflict helper already
  says why: `too_few` or `constant`. The statistics port gives a bare "not a number".
- The candidate comparison in the approval inbox keeps an unknown metric as unknown, never 0.
- There is no single verdict that says, for a comparison of two arms or takes: changed, not changed, or cannot be decided,
  with the reason and the number of pairs that actually count.

So the gap is a verdict layer on top of the unchanged statistics. Its outputs: a status, a reason, the effective sample
count, the pairs left out and why, and a rank-agreement status that is never 0 for an all-tied input.

## Which source ask each criterion stands for

| AC | Source ask | What that ask adds | Covered by |
|----|-----------|--------------------|------------|
| AC-1 | CX003-0003 | Keep the reason and eligibility when two arrangements are compared. A missing comparison must not look like a measured tie. | US1 scenarios 1 and 2 |
| AC-2 | CX007-0141 | Tell "all tied" apart from "cannot be evaluated", and show the effective sample count: ten tied pairs and two changed pairs are not the same as twelve pairs. | US1 scenario 3 |
| AC-3 | CX007-0235 | Three states: identical pairs, too little variation, and a supported difference. Constant scores give an undefined correlation, and all-zero differences give p 1. | US1 scenarios 3 and 4, US2 scenario 1 |
| AC-4 | CX008-0096 | A metric that stops (or starts) applying after an edit is its own outcome. Two missing values are never shown as evidence of equality. | US3 scenarios 1 and 2 |
| AC-5 | codex-wave-009:101 | All-tied input gives tau-b undefined with a reason, different from a systematic disagreement. | US2 scenarios 1 and 2 |
| AC-6 | CX015-0133 | When two rendered modes give identical paired measures, show "no observed change" and an undefined interval. | US1 scenario 4. The transition-usage part goes to split MG-3373b (see Assumptions). |

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: When the changed pairs are too few for the test ever to reach the threshold, what does the verdict say? → A:
  `not_supported` with the reason `threshold_unreachable` (the smallest p the test can give is not below the threshold;
  with the exact test at 0.05 that is 5 or fewer changed pairs).
  Otherwise the reason is `above_threshold`.
- Q: How does the verdict know that a pair is missing rather than never planned? → A: The input may list the expected pair
  ids. An expected id with no row is `missing`. Without that list, missing is 0 and the output says `expected: not_given`.
- Q: Which way does a difference point? → A: The difference is B minus A. `b_higher` when the median difference of the
  changed pairs is above 0, and `a_higher` when it is below.
- Q: When is an unavailable side reported as lost or gained? → A: Only in before/after mode (A is before, B is after). In
  the default arms mode the same pairs are `a_unavailable` or `b_unavailable`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A paired comparison says changed, not changed or undecided, with its count (Priority: P1)

A researcher or musician compares two arms or two takes over the same songs. Each pair has a value for side A and for side
B, or a value is unavailable, or the pair is absent. They see one verdict with a status, a reason and the effective count,
never a "tie" made out of missing data.

**Why this priority**: every comparison report reads this verdict. A false tie hides a lost comparison.

**Independent Test**: build the pair lists in memory and compare each verdict with the fixed expected one.

**Acceptance Scenarios**:

1. **Given** two arms with no pairs at all, **When** the verdict is made, **Then** it is `undefined` with the reason
   `no_pairs` and an effective count of 0. It is never `no_observed_change`.
2. **Given** pairs where every pair has at least one unavailable value, **When** the verdict is made, **Then** it is
   `undefined` with the reason `no_comparable_pairs`, and each pair is listed with its own reason.
3. **Given** ten pairs with equal values and two pairs with different values, **When** the verdict is made, **Then** it
   shows 12 comparable pairs, 10 tied and an effective count of 2. Its status is `not_supported` with the reason
   `threshold_unreachable`, because 2 changed pairs cannot reach p 0.05. It never reports an effective count of 12.
4. **Given** pairs that are all equal, **When** the verdict is made, **Then** it is `no_observed_change` with the reason
   `all_differences_zero`, an effective count of 0 and an interval that is `undefined`. The p value of 1 is not shown as
   evidence.
5. **Given** twelve changed pairs that all favour side B, **When** the verdict is made, **Then** it is `supported` with the
   direction `b_higher`, the effective count 12 and the test's p value.

---

### User Story 2 - Rank agreement is undefined for tied input, never 0 (Priority: P1)

A researcher checks whether two rankings agree. When one ranking has no variation, they see "undefined" with the reason, not
a tau-b of 0, which would read as no agreement.

**Why this priority**: an all-tied input is common in small pools and reads as a real result if it is shown as 0.

**Independent Test**: in-memory rankings.

**Acceptance Scenarios**:

1. **Given** two rankings where one is all tied, **When** agreement is made, **Then** it is `undefined` with the reason
   `constant` and the count of ranked pairs. Tau-b is null, never 0.
2. **Given** two rankings in opposite order, **When** agreement is made, **Then** it is `defined` with tau-b -1. **Given**
   fewer than two ranked items, **Then** it is `undefined` with the reason `too_few`.

---

### User Story 3 - A lost or gained metric is its own outcome (Priority: P2)

After an edit, a metric can stop applying (the bass track was removed) or start applying. The comparison shows that as
`applicability_lost` or `applicability_gained`, never as a change to or from 0. Two unavailable values are
`both_unavailable`, never "equal".

**Why this priority**: it keeps before/after comparisons honest. It depends on the per-pair reasons of US1.

**Independent Test**: in-memory before/after pairs.

**Acceptance Scenarios**:

1. **Given** a pair with a value before and an unavailable value after, **When** the verdict is made, **Then** that pair is
   listed as `applicability_lost`, left out of the effective count, and counted in `applicability.lost`.
2. **Given** a pair unavailable on both sides, **When** the verdict is made, **Then** it is listed as `both_unavailable` and
   is not counted as tied.

---

### Edge Cases

- A pair listed in the design but with no row at all is `missing` and left out of every count except `missing`.
- A value of 0 on both sides is a real tie (both measured), not `both_unavailable`.
- A non-finite number (NaN, infinity) is refused as unusable input, with the pair named.
- Duplicate pair ids are refused.
- Usage errors, all refused before any verdict: both or neither of the pair list and the rankings, an unknown option, a
  value that is neither a number nor unavailable, a threshold outside 0 to 1, or an unknown mode.
- Every verdict, `undefined` included, is a normal answer, not an error.
- The threshold for `supported` defaults to 0.05 two-sided, and can be set.
- Changed pairs that do not reach the threshold give `not_supported` with `above_threshold`, or `threshold_unreachable` when
  no result could have reached it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A paired comparison verdict MUST give a status (`supported`, `not_supported`, `no_observed_change` or
  `undefined`), a reason code, a direction when it is `supported`, and these counts: pairs, comparable, tied, effective
  (comparable minus tied) and missing.
- **FR-002**: The status MUST be `undefined` when there are no pairs (`no_pairs`) or no comparable pairs
  (`no_comparable_pairs`). It MUST be `no_observed_change` only when there is at least one comparable pair and every
  comparable pair is tied. In that case the interval is `undefined` with the reason `all_differences_zero`. Otherwise the
  test runs on the changed pairs: `supported` when its two-sided p is below the threshold, else `not_supported` with
  `threshold_unreachable` (the smallest possible p is not below the threshold) or `above_threshold`.
- **FR-003**: Each pair that is not comparable MUST be listed with its id and reason: `missing`, `a_unavailable`,
  `b_unavailable` or `both_unavailable`. In before/after mode, `b_unavailable` is shown as `applicability_lost` and
  `a_unavailable` as `applicability_gained`. A pair is `missing` only when the input lists the expected ids.
- **FR-004**: A rank-agreement result MUST give `defined` with tau-b and the count, or `undefined` with the reason
  `too_few` or `constant` and tau-b null.
- **FR-005**: The verdict MUST use the existing statistics unchanged. Their outputs MUST NOT change, so the statistics
  parity checks stay as they are.
- **FR-006**: The verdict MUST be available offline from the command line, with the same answer for the same input.

### Key Entities

- **Pair**: id, side A value (number or unavailable), side B value (number or unavailable).
- **Comparison verdict**: status, reason, direction, counts, the excluded pairs with their reasons, the test result, and
  the interval or its undefined reason.
- **Rank agreement**: status, tau-b or null, count, reason.

## Success Criteria *(mandatory)*

- **SC-001**: The five US1 inputs give the five fixed verdicts, and none of them reports a tie made out of missing data.
- **SC-002**: The ten-tied and two-changed input reports an effective count of 2 in every run.
- **SC-003**: The all-tied ranking reports `undefined` with `constant`, and its tau-b is never printed as 0.
- **SC-004**: The existing statistics outputs are byte-identical before and after the change on their recorded captures.

## Assumptions

- Smallest testable reading (the ledger text is one shared wording): one verdict layer for paired comparisons and rank
  agreement, offered as a new read-only studio command. Existing comparison readers (experiment reports, arm comparisons,
  the approval inbox) can adopt it later; that is split MG-3373c.
- The test for `supported` is the existing signed-rank test with zero differences dropped. The verdict adds no new
  statistic and no metric registry row (decision 325).
- CX015-0133 also asks for transition usage that the render experiment did not emit, and for a check that an abrupt
  transition and a smooth one differ. That is a metric validity question: split MG-3373b, which needs a research ruling.
- No provider calls, no spend, no song is changed, and stored projects replay unchanged. There is no GUI part; a comparison
  panel would be split MG-3373d in the studio window slot.
- Estimate: about 3 h for the verdict layer, the command and its checks.
