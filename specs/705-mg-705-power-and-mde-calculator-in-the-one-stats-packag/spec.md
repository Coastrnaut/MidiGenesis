# Feature Specification: Power and MDE calculator in the one stats package

**Feature Branch**: `feat/mg-705-730-metric-verification`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-705 (R6-121) Power and MDE calculator in the one stats package. Why: theme T23 (Statistical honesty tooling); informs paper reasons C20-R3, C13-R4 (moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. What must be true when done: every Round 6 entry states before the run what effect it could detect and every result states its MDE and type S/M risk (C20-R3), from one statistics implementation checked against the shipped C++ one. Basis: Faul et al. 2007, doi:10.3758/BF03193146; Gelman and Carlin 2014, doi:10.1177/1745691614551642. Acceptance: power values match reference values within 0.01 (exact cases) or the simulation's Monte Carlo error (simulated cases); the power code calls the package's statistical tests and defines none of its own; an entry whose frozen n gives power below 0.8 is refused at freeze unless labelled precision-only with a target interval half-width."

## Clarifications

### Session 2026-12-06

- Q: Simulation size? → A: 10,000 replications with seed 20261203 for simulated power; Monte Carlo SE printed beside every simulated value.
- Q: Effect metric for Wilcoxon power? → A: Standardised paired shift (mean difference / SD of differences) and, equivalently, the probability of a positive difference; both printed.
- Q: Clustered units? → A: Design effect from the entry's declared ICC (default 0.3 when none is declared) applied to the number of units; the entry records which ICC was used.
- Q: Imports under `python -I`? → A: Every Round 6 script inserts scripts/experiments/ explicitly before `from stats import`; the governance test runs each entry point with `python -I`.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Size an experiment entry before the run (Priority: P1)

An experiment runner (person or agent) asks the experiments statistics package for an entry's design analysis:
`python -I scripts/experiments/stats.py E-NN` prints, for the entry's primary test, the power at the frozen n, the n
needed for power 0.8 and the minimum detectable effect (MDE) at the frozen n, all at the entry's declared one-sided
family alpha; simulated values carry their Monte Carlo standard error.

**Why this priority**: a negative result only delimits what the test could detect (C20-R3); that bound must exist
before the run.

**Independent Test**: `governance.r6_stats_power` runs the command on a temporary entry and checks the printed fields.

**Acceptance Scenarios**:

1. **Given** an entry declaring an exact one-sided Wilcoxon signed-rank test with n, alpha and a standardised effect d,
   **When** the command runs, **Then** it prints the power at n (with its Monte Carlo SE), the n for power 0.8, the MDE
   and the equivalent probability of a positive difference.
2. **Given** a census entry (no inferential test), **Then** it reports `census` and claims no power.
3. **Given** an entry the calculator cannot read, **Then** it reports `not_sized` with the reason and claims nothing.

---

### User Story 2 - Trust the power numbers (Priority: P1)

The lead verifying evidence needs every power figure to agree with reference values computed independently.

**Why this priority**: a wrong power claim misstates what a null result means.

**Independent Test**: `governance.r6_stats_power` compares every case of the committed reference table.

**Acceptance Scenarios**:

1. **Given** the reference table (exact McNemar, exact sign test, Wilson half-widths, TOST and design-analysis cases
   from a separate closed-form enumeration script, plus a published worked example), **When** the package computes
   the same cases, **Then** exact cases agree within 0.01 (or the case's stated tolerance) and simulated cases within
   three combined Monte Carlo standard errors.
2. **Given** the reference script, **When** it is rerun, **Then** it regenerates the committed table byte for byte.
3. **Given** the package source, **Then** each statistical test (Wilcoxon, McNemar, Wilson, Holm, bootstraps, Spearman,
   Kendall, quantile) is defined exactly once, in the package, and the power code calls them.

---

### User Story 3 - Refuse an underpowered freeze (Priority: P1)

When a new entry is frozen, an entry whose frozen n gives power below 0.8 for its declared effect is refused unless it
is labelled `precision-only` with a target interval half-width.

**Why this priority**: an underpowered confirmatory entry cannot support a null; the label makes its purpose honest.

**Independent Test**: `governance.r6_stats_power` freezes three temporary entries (sized, underpowered, labelled).

**Acceptance Scenarios**:

1. **Given** an entry with power >= 0.8, **When** it is frozen, **Then** freezing succeeds.
2. **Given** an entry with power < 0.8 and no label, **Then** freezing is refused (exit 7) with a message naming the
   `precision-only` label.
3. **Given** the same entry labelled `precision-only` with a target half-width, **Then** freezing succeeds.

### Edge Cases

- Zero differences and ties: the package's rules apply (zeros dropped for the test, mid-ranks); simulated continuous
  draws have none, and any that occur go through the package test itself.
- No n reaches power 0.8 within the search bound: the n for power is reported as none.
- Clustered units: an entry that declares a cluster size m uses the design effect 1 + (m - 1) ICC (ICC 0.3 when none is
  declared) and records the ICC used and the effective n.
- Entries already frozen are not re-judged (freezing is add-only); the refusal applies to entries being frozen.
- An entry labelled `precision-only` without a target half-width is refused like an unlabelled underpowered one.
- An entry whose design the calculator cannot read (other tests, missing n or effect) is sized as `not_sized` with the
  reason printed; it is not refused at freeze (its own analysis plan states its precision), and the limitation is
  recorded in the evidence.
- Defaults when the entry does not state them: alpha 0.05 one-sided, target power 0.8, ICC 0.3.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The one statistics package MUST provide power for the paired Wilcoxon signed-rank test and the sign test
  (seeded simulation under a normal location shift, 10,000 replications, seed 20261203, Monte Carlo SE printed beside
  every simulated value; effect = standardised paired shift, printed with the equivalent probability of a positive
  difference),
  exact McNemar power by enumeration over discordant counts, Wilson and Newcombe interval half-widths, TOST power for a
  declared margin, the Spearman interval half-width, the cluster design effect 1 + (m - 1) ICC, the n for power 0.8 and
  the MDE at a given n (MDE = the smallest standardised effect whose power at that n reaches 0.8, found by bisection
  to 0.005; the n and MDE searches use 2,000 replications per step, the final power 10,000).
- **FR-002**: It MUST provide the Gelman-Carlin design analysis (power, type S error, type M exaggeration ratio) for a
  true effect and standard error at a given alpha.
- **FR-003**: Power code MUST call the package's own tests (Wilcoxon signed-rank, exact McNemar, Wilson) and define no
  statistical test of its own; random draws use an explicitly passed seeded generator, never the global one.
- **FR-004**: `python -I scripts/experiments/stats.py E-NN [--json]` MUST print the entry's sizing: kind (census,
  precision-only, sized kinds, not_sized), n, effective n, alpha, effect, power with Monte Carlo SE, n for power 0.8,
  MDE, and the freeze verdict.
- **FR-005**: Freezing a new entry MUST be refused (exit 7) when its sized power is below 0.8 and it is not labelled
  `precision-only` with a target half-width.
- **FR-006**: A committed reference table MUST be produced by a separate closed-form enumeration script (never typed
  in), regenerate byte-identically, and include at least one published worked example.
- **FR-007**: Standard library only, run with `python -I` (each entry point inserts scripts/experiments/ on its path
  explicitly; the governance test runs the entry points with `python -I`);
  offline, 0 USD; no product code changes (only test registration).

### Key Entities

- **Sizing**: kind, n, effective n, ICC, alpha, effect, probability of a positive difference, power, Monte Carlo SE,
  n for power 0.8, MDE, freeze problem.
- **Reference case**: kind, inputs, reference value, tolerance or Monte Carlo SE, source.
- **Design analysis**: power, type S, type M for a true effect and standard error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of exact reference cases agree within 0.01 (or their stated tolerance); 100% of simulated cases
  agree within three combined Monte Carlo standard errors.
- **SC-002**: 0 statistical tests defined outside the package; the power section calls the package tests.
- **SC-003**: An underpowered unlabelled entry is refused at freeze in 1 of 1 attempts; the sized and the labelled
  entries freeze.
- **SC-004**: `governance.r6_stats_power` passes and writes `.autonomy/evidence/MG-705/power-selftest.json`.
- **SC-005**: Sizing one simulated entry takes under 60 s and the governance test under 300 s on the build machine.

## Assumptions

- "power.py" in the prompt is the power section of the one package `scripts/experiments/stats.py` (owner rule: few
  Python files; the prompt's Files list names only stats.py and the test).
- Who calls the sizing: the feature agent of each experiment, before freeze. Writing the MDE and the type S/M estimates
  into each run's result.json is wired by the runner owner; this feature provides the functions and the freeze gate
  (reversible lead decision: the runner's result.json shape and its tests stay untouched here).
- Entry sizing reads the entry's "Units, sample size and power or precision" field; designs the calculator cannot read
  are reported `not_sized` and are not refused (they claim no power).
- Exact Wilcoxon p-values come from the package (exact to 300 non-zero pairs, as paired_stats.h); parity with the C++
  is checked by `governance.r6_stats_parity` (R6-002), which the power code inherits by calling the same functions.
