# Feature Specification: MG-285 Human evaluation study

**Feature Branch**: `worktree-agent-ace1233ba474d8409` (spec directory `285-mg-285-human-evaluation-study`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-285 Human evaluation study: Collect owner/volunteer listening on melody, coherence, groove, emotion, arrangement, overall preference and usability. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Actual consented responses or blocked; uncertainty and sample limitations reported. Use existing MidiGenesis code and preserve historical gates."

**Run context**: autonomous run. No human participant exists and none may be invented. The acceptance criterion
allows "actual consented responses **or blocked**"; this feature therefore delivers the complete, ready-to-run study
package and analysis pipeline, verifies the analysis on clearly labelled synthetic data only, and records the study
itself as owner-blocked (real participants are needed). `docs/protocol/human-evidence.json` stays `pending`.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Genuine blocker: real participants (owner-run).

- Q: Which tests form the Holm family? → A: every preregistered primary (outcome, comparison) cell: O1, O3 and O6 x A1vsA0, A2vsA1, A3vsA1, A4vsA1 = 12 cells; a cell that was not run (no data, or A4 without owner consent) enters with p = 1, so m = 12 is fixed before any data exist. The human study alone can report its O6 cells with the Holm decision computed over the full family when the metric cells are supplied, else over the declared family it was given (stated in the report).
- Q: How are ratings of several raters combined per stimulus? → A: arithmetic mean over all locked raters of that stimulus (every rater rates every stimulus in the MG-284 design); the median is reported as a sensitivity analysis only. Recorded in draft preregistration version 2.
- Q: What is resampled in the bootstrap and how is the interval formed? → A: the (prompt, seed) pairs of one comparison are resampled with replacement (n draws), the rank-biserial r is recomputed, 10 000 resamples with the project random stream seeded 20261130 per comparison; the 95% interval is the 2.5% and 97.5% sample quantiles (Hyndman-Fan definition 7, register S110).
- Q: How is consent captured without storing personal data? → A: each extended form carries a line `# consent: yes` that the volunteer (or the owner on their behalf after reading the information sheet aloud) sets; forms carry only the rater slot id, never names or free text; a form without `yes` is refused (`study.no_consent`). Signed paper consent, if the owner wants one, stays outside the repository.
- Q: Where is the blocked status recorded, and is version 2 frozen? → A: `docs/protocol/human-study/status.json` (`owner-blocked`, zero participants and ratings, prerequisites); `human-evidence.json` is untouched. Preregistration version 2 is added as a **draft** (new file plus a new index entry; the v1 entry is untouched); it must be frozen by the owner (or the lead with a recorded rationale) before any rating is collected.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the preregistered analysis on locked ratings (Priority: P1)

When the owner has collected locked rating forms (MG-284 export), they run one analysis that follows the
preregistration exactly: ratings of several raters are combined into one value per stimulus by the documented rule,
paired (prompt, seed) differences are formed for each preregistered comparison, a Wilcoxon signed-rank test gives a
p-value, Holm step-down correction is applied across the preregistered primary family, and each comparison gets a
matched-pairs rank-biserial effect size with a bootstrap confidence interval (10 000 resamples, seed 20261130). The
report states sample sizes, excluded pairs, uncertainty and limitations, and carries the data provenance.

**Why this priority**: without a verified analysis the study cannot produce honest results even when participants
exist; it is the only part that can be fully verified now.

**Independent Test**: on synthetic datasets with a known shift the analysis detects it; on synthetic null datasets
the false-positive rate is near alpha; on fixed small datasets every statistic equals an independent reference
implementation; repeated runs are byte-identical.

**Acceptance Scenarios**:

1. **Given** a synthetic-test export with two arms and a constructed shift, **When** the analysis runs, **Then** the
   report gives W+, W-, n (non-zero pairs), zeros dropped, exact two-sided p, Holm-adjusted decision, rank-biserial r
   and its 95% bootstrap CI, and labels the whole report "synthetic-test: not human evidence".
2. **Given** an export that is not locked, mixes provenance, or lacks a preregistered arm, **When** the analysis
   runs, **Then** it refuses with a typed error or reports the comparison as not run, never as a result.
3. **Given** a comparison that was not run (for example A4 without owner consent), **When** Holm is applied,
   **Then** the not-run cell enters the family with p = 1 so the family size does not shrink after seeing data.

---

### User Story 2 - Prepare the volunteer study package (Priority: P1)

The owner gets everything needed to run the study with volunteers: an information sheet and consent text, listening
instructions, the per-stimulus questionnaire (preregistered R1 coherence and R2 description match, plus exploratory
melody, groove, emotional expression, arrangement and overall preference), a short usability questionnaire for
people who also used the application, the session plan (stimulus generation from the protocol arms through the
MG-284 tooling, timing and breaks), the sample-size justification, and the rater-combination rule, added as a new
draft preregistration version 2 because version 1 does not state it.

**Why this priority**: the acceptance alternative "actual consented responses" is only reachable with this package.

**Independent Test**: extended rating forms are generated for every rater slot with all scales; filled synthetic
forms parse; forms without a consent confirmation, with out-of-range values or with a wrong provenance are refused;
the protocol checker still passes with version 1 frozen and unchanged.

**Acceptance Scenarios**:

1. **Given** a built MG-284 study package, **When** the extended forms are generated, **Then** each form lists the
   rater's order with empty cells for every scale and a consent line that must be confirmed before ratings count.
2. **Given** a form marked consent "no" or left blank, **When** it is imported, **Then** it is refused
   (`study.no_consent`) and none of its ratings enter any export.
3. **Given** the new preregistration version 2, **When** `protocol_check.py check` runs, **Then** version 1 is still
   frozen with its recorded hash and version 2 is a valid draft naming predecessor 1 and a rationale.

---

### User Story 3 - Know the study status and the sample limits (Priority: P2)

Anyone reading the project sees that the human study has not been run, why (owner-blocked: real participants
needed), what the planned sample can and cannot detect (simulated power under stated planning assumptions), and that
no project document reports human ratings.

**Why this priority**: honesty about missing evidence is a constitutional requirement.

**Independent Test**: a machine-readable status record says `owner-blocked`, lists the prerequisites, and has no
results; a test refuses any status record that claims results while human evidence is pending.

**Acceptance Scenarios**:

1. **Given** the repository, **When** the status record is read, **Then** it says `owner-blocked`, has zero
   participants and zero ratings, and names the steps the owner must take.
2. **Given** planning assumptions (between-stimulus spread, rater noise, effect size, raters, pairs), **When** the
   power simulation runs, **Then** it reports the estimated power with a Monte Carlo standard error and labels the
   result "simulation under assumptions, not data".

### Edge Cases

- All paired differences zero: the test reports n = 0, p = 1, r = 0 and "no non-zero differences".
- Ties among absolute differences: mid-ranks; the exact null distribution is computed with the tied ranks.
- Fewer than 6 non-zero pairs: the smallest attainable two-sided p exceeds 0.05; the report says so.
- Missing (unrated) stimulus or unknown value: the pair is excluded and counted.
- A rater withdraws before unsealing: their form is removed; the package is rebuilt with the remaining slots (MG-284).
- Synthetic and owner-run forms mixed: the export is `mixed` and the analysis is labelled not human evidence.
- Bootstrap resample with all-zero differences: r = 0 for that resample (documented convention).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST implement the Wilcoxon signed-rank test on paired differences with zero differences
  dropped, mid-ranks for ties and an exact two-sided p-value from the permutation distribution of the tied ranks.
- **FR-002**: The analysis MUST implement Holm step-down correction over a declared family; not-run cells MUST enter
  with p = 1.
- **FR-003**: The analysis MUST compute the matched-pairs rank-biserial correlation r = (W+ - W-) / (W+ + W-) and a
  percentile bootstrap 95% CI over resampled pairs with 10 000 resamples and seed 20261130 (preregistered values).
- **FR-004**: Ratings of several raters MUST be combined per stimulus by the arithmetic mean of all locked raters'
  ratings (rule recorded in preregistration version 2, with the median as a stated sensitivity analysis).
- **FR-005**: Every report MUST carry the data provenance; only all-owner-run data with consent may be called human
  evidence; synthetic reports MUST say "synthetic-test: not human evidence".
- **FR-006**: The study package MUST contain an information sheet, consent text, instructions, the questionnaire, the
  usability questionnaire, the session plan and the sample-size justification.
- **FR-007**: Extended rating forms MUST carry all study scales and a consent confirmation; imports MUST refuse
  missing consent, out-of-range values, partial forms and unknown provenance.
- **FR-008**: The project MUST record the study status as owner-blocked with zero participants and zero ratings; the
  human-evidence record MUST stay pending.
- **FR-009**: A power simulation MUST estimate the probability of a Holm-significant result for stated planning
  assumptions and report its Monte Carlo standard error.
- **FR-010**: Version 1 of the preregistration and its index entry MUST stay byte-identical; version 2 is a new file.
- **FR-011**: All analysis code MUST be deterministic, Qt-free and network-free.
- **FR-012**: The Holm family MUST be the 12 preregistered primary cells (O1, O3, O6 x four comparisons) unless the
  caller declares another family, which the report then names.
- **FR-013**: Preregistration version 2 MUST be a draft until frozen before data collection; the status record MUST
  list freezing it as a prerequisite.

### Key Entities

- **Study scale**: id, question, levels, role (primary / secondary / exploratory / usability).
- **Rating table**: one row per (rater, stimulus) with arm, prompt, seed and scale values, plus provenance.
- **Comparison result**: comparison, outcome, pairs, excluded, W+, W-, p, Holm decision, r, CI, notes.
- **Study status**: status, participants, ratings, prerequisites, limitations.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On fixed synthetic datasets, every statistic matches an independent reference implementation within
  1e-9 (p, r) and exactly (W+, W-, n).
- **SC-002**: With a constructed shift of 1 scale point and 30 pairs, the shift is detected in at least 95% of 200
  synthetic replications; under the null the rejection rate is within 0.02..0.08 over 400 replications.
- **SC-003**: Two runs on the same input produce byte-identical reports.
- **SC-004**: 100% of refused-form cases (no consent, out of range, partial, wrong provenance) are refused with the
  documented error code.
- **SC-005**: The repository contains zero human ratings and the status record says owner-blocked.

## Assumptions

- The owner decides who participates and is responsible for any local ethics or data-protection requirement; the
  package text says so and does not claim institutional approval.
- Exploratory scales and the usability questionnaire are original wording; no standardized instrument is copied.
- The power simulation uses normal planning distributions as stated assumptions; it is not a data-based estimate.
- Holm (1979) is not in the research register (no verifiable record found); the procedure is defined explicitly.
