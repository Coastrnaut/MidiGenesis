# Feature Specification: Round 6 power recheck (RP-175)

**Feature Branch**: `research/paper` (feature directory `specs/rp-175-r6-power-recheck`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-175 Round 6 power recheck: for every contrast and reanalysis entry of docs/lab/round6/experiments-r6.md, extract n, test, alpha, sidedness and assumed effect with source; recompute power or MDE (exact binomial or fixed-seed simulation) with family and round-level Holm worst case; flag underpowered, trivial, inconsistent entries and support rules met without the registered test; check E63's 0.10 non-inferiority margin at 22 held-out prompts; propose generator-level fixes."

## Clarifications

### Session 2026-12-03

Answered by the agent with documented defaults (no owner gate; research output only).

- Q: What counts as a plausible effect when the paper holds no baseline for an entry? → A: none is assumed; the MDE at 80% power is reported at both Holm levels and the entry is flagged underpowered only when the MDE exceeds an effect the design itself names (its own power sentence) or a paper result.
- Q: Which simulation model is used for rank tests on paired brief or song values? → A: normal paired differences with standardised effect d (the model the registered power sentences assume), exact signed-rank critical values by enumeration, 20,000 replicates, seed 20261203.
- Q: How are the round-level pass probabilities for the Holm step-down simulation chosen? → A: per entry, the recomputed power at the plausible effect where one exists, 1.0 for by-construction rejections, and a stated scenario value otherwise; each value and its basis is listed in the report.
- Q: Which E63 SD grid is used? → A: prompt-level SD 0.10, 0.15, 0.20, 0.25, plus the SD implied by the entry's own precision sentence (bootstrap half-width 0.15).
- Q: Does the 500-word limit cover the table? → A: the limit applies to the findings report returned to the lead; power-recheck.md holds the full table and derivations.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lead sees which registered primaries can pass (Priority: P1)

The research lead reads one recheck table listing every `contrast` and `reanalysis` entry of the Round 6
preregistration with its n, test, alpha, sidedness, assumed effect and source, the recomputed power or minimum
detectable effect (MDE) at the family Holm threshold and at the round-level Holm threshold, and a flag.

**Why this priority**: the preregistration freezes by entry hash; fixing a power problem after the freeze is a
logged deviation, so the problems must be found before the freeze.

**Independent Test**: run the recheck script; every contrast and reanalysis entry appears exactly once in its
output and in the report table.

**Acceptance Scenarios**:

1. **Given** the 42-entry preregistration, **When** the script runs, **Then** it covers all 18 contrast and all
   3 reanalysis entries and no other weight.
2. **Given** a contrast entry, **When** its power is recomputed, **Then** power (or MDE at 80% power) is given at
   alpha 0.05 / m_family and at alpha 0.05 / m_round, with the effect source named (paper result X1-X8 or
   "no source; MDE reported").
3. **Given** two runs of the script, **When** outputs are compared, **Then** they are byte-identical (fixed seeds).

### User Story 2 - Lead gets a concrete generator-level fix per flag (Priority: P1)

For every flagged entry the report proposes one fix stated at generator level (new n, test, margin, weight or
primary) that the lead can apply in `r6_experiments.py`.

**Why this priority**: research does not edit the generator; the lead applies the fixes.

**Independent Test**: every row flagged in the report has a non-empty fix column naming the field that changes.

**Acceptance Scenarios**:

1. **Given** a flagged entry, **When** the lead reads the row, **Then** the flag category (underpowered, trivial,
   inconsistent, support-without-test) and one fix are stated.

### User Story 3 - E63 margin check (Priority: P2)

The report states the power of E63's non-inferiority test (margin 0.10, 22 held-out vs 30 tuning prompts) when
the true difference is 0, over a range of plausible prompt-level SDs, and the margin or n that reaches 0.8.

**Independent Test**: the script prints an E63 block with power at SD 0.10, 0.15, 0.20, 0.25 by normal
approximation and by a fixed-seed bootstrap simulation.

**Acceptance Scenarios**:

1. **Given** the E63 design, **When** the check runs, **Then** power at true difference 0 is reported for both the
   family alpha and the round-level alpha, with the n or margin needed for 0.8.

### Edge Cases

- An entry whose primary cannot vary under the manipulation (power 0 or 1 by construction) is flagged trivial,
  not given a power figure.
- An entry with no effect-size source is given an MDE instead of a power.
- A test that is undefined on the expected data (zero variance at a ceiling) is flagged inconsistent.
- Reanalysis entries have no test; they are checked only for consistency with the descriptive convention.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recheck MUST cover every entry of weight `contrast` or `reanalysis` in
  `docs/lab/round6/experiments-r6.md` and no other.
- **FR-002**: For each entry it MUST record n (units for the primary), test, alpha, sidedness, assumed effect and
  the effect source (a named X1-X8 or X8 result in docs/lab/paper, or "none").
- **FR-003**: Power MUST be computed by exact binomial enumeration or by simulation with fixed seeds (seed family
  20261203); normal approximations may be shown only beside an exact or simulated figure.
- **FR-004**: Power or MDE MUST be given at the family worst case alpha 0.05 / m_family and at the round-level worst
  case alpha 0.05 / m_round, where m_round is the number of registered primaries with a claim family.
- **FR-005**: Each entry MUST receive zero or more flags from: underpowered (power < 0.8 at a plausible effect, i.e. a paper result or the effect the entry's own power sentence names),
  trivial (a null that is rejected or a primary that cannot move by construction), inconsistent (power sentence,
  method or fallback disagree with the recomputation or data type), support-without-test (the support predicate
  can be met without the registered test deciding it).
- **FR-006**: Every flag MUST carry one generator-level fix (new n, test, margin, weight or primary).
- **FR-007**: The E63 check MUST report power at true difference 0 for margin 0.10 at n = 22 vs 30 and the margin
  or n reaching power 0.8.
- **FR-008**: The report MUST state the count of OK entries and the round-level Holm implication (how many
  primaries could realistically pass), using a Holm step-down simulation over assumed p distributions.
- **FR-009**: The script MUST run under `python -I` with the standard library only, make no network access and
  read no credential file; it MUST NOT modify any file other than printing to standard output.
- **FR-010**: The report MUST stay within docs/lab/round6/power-recheck.md and the script within
  docs/lab/round6/tools/power_recheck.py; no other round6 file is edited.

### Key Entities

- **Entry recheck row**: entry id, weight, family, m_family, n, test, alpha, sidedness, assumed effect, source,
  power_family, power_round (or MDEs), flags, fix.
- **E63 block**: SD grid, power by normal approximation and by bootstrap simulation, required n or margin.
- **Holm summary**: m_round, assumed pass probabilities, expected and simulated number of round-level passes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 21 of 21 contrast and reanalysis entries appear in the report table (18 contrast, 3 reanalysis).
- **SC-002**: 100% of flagged rows carry a fix.
- **SC-003**: Two script runs give identical output.
- **SC-004**: The findings report returned to the lead is under 500 words (power-recheck.md holds the full table), and
  every checklist has 0 unticked items.

## Assumptions

- m_round = 18 registered primaries with a claim family (17 families; C13-R1 holds E43 and E59).
- Effect sizes come from docs/lab/paper/experiments.md (X1-X7) and docs/lab/paper/exp/x8-results.* (X8); where the
  paper has no baseline the MDE is reported.
- Holm worst case means the first step of the step-down (alpha / m); the step-down simulation gives the realistic
  count.
- The recheck is research output; fixes are proposals applied by the lead in the generator.
