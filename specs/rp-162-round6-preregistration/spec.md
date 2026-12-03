# Feature Specification: RP-162 Round 6 experiment preregistration

**Feature Branch**: `claude/research-round6-plan-582249` (research ledger feature RP-162; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: "experiments-r6.md: the preregistration for each new experiment (RQ, design, sample size and power reasoning, primary metric, analysis plan, stopping rule, exclusion rules, how results go back into the paper's claims, including null and contrary outcomes)."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults.

- Q: What are the default statistical conventions? → A: Alpha 0.05 two-sided; one primary metric per experiment; Holm correction across secondaries; Wilson 95% intervals for proportions; percentile bootstrap (10,000 resamples, fixed seed) for medians and differences; units fixed before the run, cluster-aware where items share a song.
- Q: How are deterministic experiments powered? → A: As censuses of frozen sets: any single mismatch falsifies; the report gives the count and a Wilson interval for the identity rate.
- Q: What freezes the preregistration? → A: The entry text is committed and its sha256 recorded in the run manifest before the first run; the runner refuses a run whose registered hash differs; every change after freezing is a logged deviation.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering runs an experiment exactly as registered (Priority: P1)

An agent implementing an experiment feature finds its entry E-NN with everything needed to run and analyse it without
choices left open after data are seen.

**Independent Test**: each entry has all required fields (below) and names the feature(s) that build and run it.

**Acceptance Scenarios**:

1. **Given** an entry, **When** a validator scans it, **Then** all fields are present and non-empty.
2. **Given** an entry with an inferential test, **When** read, **Then** sample size has a power or precision argument
   (effect size of interest, alpha, power or interval width) or an explicit statement why it is a descriptive census.

---

### User Story 2 - Research lead integrates results (Priority: P2)

**Independent Test**: each entry lists claim/reason targets and the wording consequence under support, null and
contrary results.

### Edge Cases

- Deterministic experiments (byte identity): the "sample" is a census of a frozen set; one mismatch falsifies.
- Capped LLM experiments: the stopping rule includes the spend cap; partial runs are reported, never re-run silently.
- Exclusions: only pre-declared technical failures (crash with recorded exit code, provider error) are excluded, and
  all are counted and reported.

## Requirements *(mandatory)*

- **FR-001**: Each entry MUST have: id, title, RQ, claims/reasons, feature(s), design (arms, baselines, ablations),
  units and sample size with power/precision reasoning, primary metric, secondary metrics, analysis plan (test,
  alpha, correction, interval), stopping rule, exclusion rules, seeds and pinning, cost class, falsifier, results back
  to the paper (support / null / contrary).
- **FR-002**: Entries MUST forbid listening judgements and participants, and treat metrics as diagnostics.
- **FR-003**: A freeze rule MUST say the entry is hashed and committed before the first run, and deviations are logged.
- **FR-004**: Multiplicity MUST be handled (one primary metric per experiment; Holm across secondaries).
- **FR-005**: Every experiment named by a ledger-proposal feature MUST have an entry, and vice versa.
- **FR-006**: Entries with provider arms MUST state the offline mock arm, the owner cap as a stopping condition, recorded consent, no silent provider fallback and no automatic resend of uncertain requests.

## Success Criteria *(mandatory)*

- **SC-001**: validator: 0 missing fields; 1:1 match with ledger-proposal experiment ids.
- **SC-002**: quality-gate scan clean.

## Assumptions

- Research writes the preregistration; engineering runs it; the research lead integrates results into the paper.

- Existing paper conventions apply (Wilson intervals for proportions, cluster-aware units as fixed after X4's
  deviation, seed 20261203 family for brief generation).
