# Feature Specification: Equivalence testing (TOST) and null-result wording guard

**Feature Branch**: `feat/mg-708-722-stats-validity`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-708 (R6-122) Two one-sided tests against a smallest effect size of interest declared
in the frozen entry: paired location (Wilcoxon-based TOST and Hodges-Lehmann 90% interval inclusion), paired
proportions (Newcombe paired score interval), independent proportions (Newcombe hybrid score interval), and
correlations (Fisher z); every result gets one of `difference`, `equivalent within +/-margin`, `difference but within
margin`, `inconclusive`. A wording guard scans result.md files: `no effect`, `no difference`, `did not change`,
`same as` are allowed only next to an `equivalent` outcome, `significant` only with a family-adjusted p from the
multiplicity registry, and every null names its margin and MDE. Acceptance: TOST p-values and intervals match
hand-computed values; a planted result.md that says 'no effect' with an inconclusive outcome fails the guard, the
corrected wording passes; an entry with a null branch but no margin is refused at freeze; ctest
governance.r6_stats_tost, governance.r6_null_wording."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A null result is tested for equivalence against a declared margin (Priority: P1)

An analysis whose primary is not significant tests equivalence against the margin (smallest effect size of interest)
that its frozen entry declares, and labels the result with one of four outcomes, so "no difference" is claimed only
when the data show it within the margin.

**Why this priority**: absence of evidence is not evidence of absence; the paper's null branches (C13-R4, C20-R3)
must not read as "no effect" when the test was only underpowered.

**Independent Test**: the four TOST families reproduce hand-computed p-values and intervals, and the outcome rule
gives each of the four labels on planted inputs.

**Acceptance Scenarios**:

1. **Given** paired differences and a margin m, **When** the paired-location TOST runs, **Then** it reports the two
   one-sided Wilcoxon p-values on d + m (greater) and d - m (less), their maximum as the TOST p, and the exact
   Hodges-Lehmann 90% interval, all equal to a hand computation.
2. **Given** paired or independent proportions and a margin, **When** the TOST runs, **Then** it reports the Newcombe
   90% interval (paired score or hybrid score) and equivalence when that interval lies inside (-m, m).
3. **Given** a correlation r on n units and a margin, **When** the TOST runs, **Then** it reports the two one-sided
   Fisher-z p-values and the 90% interval, equal to a hand computation.
4. **Given** the difference test and the equivalence test, **When** the outcome is labelled, **Then** it is
   `difference` (difference only), `equivalent within +/-m` (equivalence only), `difference but within margin` (both)
   or `inconclusive` (neither).

---

### User Story 2 - Result wording never overclaims (Priority: P1)

The wording guard reads every result.md and refuses the overclaiming phrases, an unadjusted "significant" and a null
without its margin and MDE.

**Why this priority**: the paper quotes results; wording that overclaims a null or a raw p is the failure the review
named.

**Independent Test**: a planted result.md saying "no effect" next to an inconclusive outcome fails; the corrected
wording passes; the runner's own null result.md passes.

**Acceptance Scenarios**:

1. **Given** a result.md with "no effect" in a paragraph whose outcome is inconclusive, **When** the guard runs,
   **Then** it fails naming the file, line and phrase.
2. **Given** the corrected wording ("equivalent within +/-0.2"), **When** the guard runs, **Then** it passes.
3. **Given** "significant" without a family-adjusted p and a claim-reason family id in the paragraph, **When** the
   guard runs, **Then** it fails.
4. **Given** a null result.md without a margin or without an MDE, **When** the guard runs, **Then** it fails.
5. **Given** a runner dry run of a planted null entry, **When** the guard scans its result.md, **Then** it passes and
   the file names the margin and the MDE.

---

### User Story 3 - Margins are declared before the run (Priority: P2)

A new contrast entry whose null branch can happen must name its margin in the frozen text, so the margin is never
chosen after seeing the data.

**Why this priority**: a margin picked after the data would make any null look equivalent; it
matters for new entries only, so P2.

**Independent Test**: freezing a planted contrast entry with a null branch and no margin is refused (exit 7).

**Acceptance Scenarios**:

1. **Given** a new contrast entry whose `Back to the paper if null` has no `margin <number>`, **When** it is frozen,
   **Then** the freeze is refused naming the entry.
2. **Given** the same entry with `margin 0.2`, **When** it is frozen, **Then** it is accepted.

### Edge Cases

- Margin not positive: TOST refused (value error) with the reason; no outcome.
- Paired location with too few differences for any exact 90% Hodges-Lehmann limit: interval infinite, never
  equivalent.
- Correlation with n <= 3, or |r| = 1: not estimable (nan, reason); outcome inconclusive.
- Proportions with an empty arm: not estimable; outcome inconclusive.
- A recorded (already frozen) entry without a margin is not re-judged (add-only freeze); the runner then states
  "margin: not declared" and the result can never be labelled equivalent.
- The quoted frozen consequence (`Back to the paper: "..."`) is preregistered text and exempt from the phrase rules;
  the result's own lines are not.

## Clarifications

### Session 2026-12-06

- Q: Is equivalence for paired location decided by the TOST p or the interval? → A: Both must hold (TOST p < 0.05 and
  the exact HL 90% interval inside (-m, m)); conservative, both reported.
- Q: Which difference test feeds the outcome label? → A: Paired location: the two-sided Wilcoxon p < 0.05;
  proportions and correlations: the 95% interval excludes 0.
- Q: What counts as "next to" an equivalent outcome? → A: The same paragraph (lines between blank lines) of the
  result.md contains `equivalent within`.
- Q: Which standard error for Spearman correlations? → A: Bonett and Wright (2000): sqrt((1 + r^2 / 2) / (n - 3));
  Pearson uses 1 / sqrt(n - 3).
- Q: Where do the pieces live? → A: TOST in scripts/experiments/stats.py; the wording guard (pure text) in
  run_experiment.py, applied to the runner's own result.md and exposed as `evidence.py wording` over the committed
  results; the margin rule in freeze.py. No provider, network or spend (offline, 0 USD).
- Q: In which unit is the margin? → A: The unit of the primary estimate (paired difference for location, risk
  difference for proportions, correlation for correlations); the margin is symmetric (+/-m) and must be > 0.
- Q: What text declares a margin at freeze? → A: The word `margin` followed (within 12 characters, e.g. `margin +/-`,
  `margin of`) by a positive number in the entry's `Back to the paper if null` field; the first such number is the
  margin.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The package MUST give a paired-location TOST (Wilcoxon one-sided tests on d + m and d - m, TOST p = the
  larger) with the exact Hodges-Lehmann 90% interval (Walsh-average order statistics).
- **FR-002**: The package MUST give proportion TOSTs from the Newcombe paired score and hybrid score 90% intervals.
- **FR-003**: The package MUST give a correlation TOST by Fisher z (two one-sided z tests, 90% interval).
- **FR-004**: Every TOST result MUST carry kind, margin, estimate, 90% and 95% intervals, the TOST p where defined,
  the difference p where defined and exactly one outcome of the four labels.
- **FR-005**: The wording guard MUST refuse `no effect`, `no difference`, `did not change`, `same as` outside a
  paragraph containing `equivalent within`; `significant` outside a paragraph with `adjusted p` and a `Cxx-Rn` id; and
  a null result.md that does not name a numeric margin (or `margin: not declared`) and the MDE. Phrases match
  case-insensitively on word boundaries; `no effect size` is not the phrase `no effect`; `significant` covers
  `significantly`, `non-significant` and `not significant`.
- **FR-006**: The runner's result.md MUST name the margin and the MDE for a null outcome and render an equivalence
  block when the analysis returns one; it MUST pass the guard, and should it ever fail, the runner records each
  violation in deviations.md (never silently).
- **FR-007**: `evidence.py wording [PATH ...]` MUST scan the given files (default: every committed result.md under the
  results folder) and exit 5 on any violation, 3 when a named path cannot be read, 0 otherwise.
- **FR-008**: Freezing a new contrast entry whose null branch is not `n/a` / `not applicable` and names no
  `margin <number>` MUST be refused (exit 7); the margin is the first positive number within 12 characters after the word
  `margin`, in the unit of the primary estimate.

### Key Entities

- **TOST result**: {kind, margin, estimate, interval90, interval95, p_lower, p_upper, p_tost, p_difference,
  equivalent, different, outcome, method, n}.
- **Wording violation**: {file, line, rule, text}.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The paired-location TOST p-values and HL limits equal brute-force enumeration; Fisher-z values equal an
  independent computation; proportion intervals equal the hand-computed Newcombe limits (0 differences beyond 1e-9).
- **SC-002**: Each of the four outcome labels is produced by a planted input (4 of 4).
- **SC-003**: The planted "no effect" + inconclusive result.md fails and its corrected wording passes; 3 further planted
  violations (unadjusted significant, null without margin, null without MDE) fail; the runner's null result.md passes.
- **SC-004**: A new contrast entry without a margin in its null branch is refused at freeze; with one it is accepted.
- **SC-005**: governance.r6_stats_tost and governance.r6_null_wording pass and write
  `.autonomy/evidence/MG-708/tost-selftest.json` and `.autonomy/evidence/MG-708/wording-selftest.json`.

## Assumptions

- Analyses return an `equivalence` block (from the TOST functions) for their primary; this feature ships the functions,
  the guard and the runner rendering.
- Recorded entries keep their null branches; several use the guarded phrases inside the quoted preregistered text,
  which stays exempt; new entries are held to the margin rule.
