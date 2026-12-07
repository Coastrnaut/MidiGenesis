# Feature Specification: `studio stats proportion` (Wilson, Clopper-Pearson, exact binomial, rule of three, McNemar, Fisher, Newcombe)

**Feature Branch**: `feat/mg-898-902-stats-parity-1` (spec directory `900-mg-900-studio-stats-proportion`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-900, Round 7 group G7a (Stats parity I), predecessor MG-898 (the determinism base). Scope and acceptance:
docs/lab/engineering/rounds/round7/round7-plan.md section 6, MG-900; research conditions (a) and (e) (Wilson,
binomial, McNemar and rule of three are among the methods an entry may use only after its stats feature passes);
docs/lab/paper/v2/equivalence-checklist.md section 1 (conditions 7 and 9).

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): each question is answered with the recommended default and
recorded here as a reversible lead decision.

- Q: Does the command take `--clusters` as the plan sketch lists? → A: No: no stats.py proportion function takes
  clusters; a clustered proportion interval is a cluster bootstrap of the 0/1 values and goes through
  `studio stats bootstrap` (MG-902). An unknown `clusters` param exits 2 (FR-001, FR-009).
- Q: Which Wilson z is used at level 0.95? → A: The registered constant 1.959963984540054 (stats.py's default
  argument); at any other level `_z(level)`, as stats.py's risk-difference functions do (FR-005).
- Q: How is the MDE rounded? → A: As stats.py: Python `round(x, 6)` (correctly rounded to six decimals); null with
  the note "no test of size n can reject at this power" when stats.py returns None (FR-002).
- Q: How is `p` chosen for the paired form when stats.py's McNemar returns one p per alternative? → A: The command
  calls `mcnemar_exact(b, c, alternative)` once for the chosen alternative and also reports all three under
  `mcnemar.p_two_sided`, `p_greater`, `p_less` so a caller never needs a second call (FR-003).
- Q: What does the result hold for `p` in the independent form? → A: Fisher's p of the chosen alternative; the
  risk-difference interval has no p (FR-004, FR-005).
- Q: How are params and result keys declared that the studio catalog schema subset cannot type (null entries, mixed
  shapes, exclusive bounds)? → A: (reversible lead decision, 2026-12-07, after the first full Release suite) The
  subset allows one type per value and no exclusive bounds. Inline `--params` use single-typed schemas (bounds as
  minimum/maximum; the open interval (0, 1) is still enforced by the command, exit 2); null or non-numeric list
  entries go in a `--data FILE`, which is merged after schema validation and handled as stats.py does; nullable or
  mixed-shape result keys are named in the output schema description under "Keys outside the schema subset", and the
  condition 9 key-presence check of the cli test reads that list as well as the declared properties.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One call gives every proportion result an analysis needs (Priority: P1)

An experiment script has counts: k successes in n trials, a paired 2x2 table, or two independent groups. It needs the
estimate, the Wilson and Clopper-Pearson intervals, the exact binomial p values, the rule-of-three bound and the
binomial MDE, or the McNemar test, Fisher's test, Newcombe's risk-difference interval and the McNemar odds ratio, with
exactly the numbers stats.py gives.

**Why this priority**: entries e06, e29, e57, e63 and e52 migrate only after this command reproduces stats.py.

**Independent Test**: `studio stats proportion` on synthetic counts returns the stats.py values (governance parity)
and the committed real captures (cli test).

**Acceptance Scenarios**:

1. **Given** `{"k": 3, "n": 20}`, **When** the command runs, **Then** the result holds the estimate 0.15, the Wilson
   interval equal to `stats.wilson(3, 20)`, the Clopper-Pearson interval equal to `stats.clopper_pearson(3, 20)`, the
   exact binomial p values equal to `stats.binomial_exact(3, 20, 0.5)` and the rule-of-three row equal to
   `stats.rule_of_three(3, 20)` (not applicable: events observed).
2. **Given** `{"k": 0, "n": 50, "p0": 0.1, "mde_power": 0.8}`, **When** the command runs, **Then** the rule-of-three
   bound is 0.06 and the MDE equals `stats.binomial_mde(50, 0.1, 0.05, 0.8)`.
3. **Given** a paired table `{"a": 10, "b": 7, "c": 2, "d": 11}`, **When** the command runs, **Then** the result
   holds `stats.mcnemar_exact(7, 2, alternative)`, `stats.paired_risk_difference(10, 7, 2, 11, level)` and
   `stats.mcnemar_odds_ratio(7, 2, level)`.
4. **Given** two groups `{"k1": 12, "n1": 20, "k2": 5, "n2": 20}`, **When** the command runs, **Then** the result
   holds `stats.risk_difference(12, 20, 5, 20, level)` and `stats.fisher_exact(12, 8, 5, 15)`.

---

### User Story 2 - The port reproduces the validation fixtures before anything uses it (Priority: P1)

**Why this priority**: research condition (a): no window in which a bound method id lacks a validated function.

**Independent Test**: `core.r7_stats_proportion` checks the library against every case of the reference files
exact_mcnemar, exact_binomial, fisher_exact, rule_of_three and wilson_ci with the stats.py check rule;
`governance.r6_stats_parity` compares the command with stats.py on every one of those cases plus synthetic cases.

**Acceptance Scenarios**:

1. **Given** the five reference files, **When** `core.r7_stats_proportion` runs, **Then** every expected output is
   met within the case tolerance (closed 1e-6 unless the case names another) and the method ids match.
2. **Given** the reference and synthetic cases, **When** `governance.r6_stats_parity` runs, **Then** every field of
   the command result equals the stats.py output exactly (same bits, same int/float type, NaN and infinities as null),
   and a planted perturbation is reported.

---

### User Story 3 - No trials, impossible counts and bad options are handled as stats.py does (Priority: P2)

**Independent Test**: cli cases for n = 0, k > n and refusals.

**Acceptance Scenarios**:

1. **Given** `{"k": 0, "n": 0}`, **When** the command runs, **Then** it exits 0 with `estimable: false`, the stats.py
   reasons ("no trials" for the binomial test, "no units" for the rule of three) and null intervals.
2. **Given** a negative count, a non-integer count, k > n, or a table with a negative cell, **When** the command runs,
   **Then** it exits 2 `studio.usage.params`.
3. **Given** no counts, or counts of two forms at once, **When** the command runs, **Then** it exits 2.

### Edge Cases

- Counts large enough that binomial coefficients exceed 64 bits: computed exactly with integer arithmetic and
  converted to floating point as Python does (correctly rounded), so Fisher and McNemar p values stay bit-equal.
- Binomial coefficients too large for a float (n above about 1,030 in the binomial test): stats.py raises
  OverflowError; the command reports exit 1 `studio.stats.oracle_error` rather than inventing a value.
- p0 of 0 or 1: as stats.py (0 ** 0 is 1); p0, level and alpha are used as floats (Python `float(x)`), so an integer
  p0 of 0 or 1 gives float results.
- A count or total above 10,000: exit 2 (exact Fisher and McNemar arithmetic grows with the square of the digits;
  stats.py itself overflows in the binomial test far below this).
- b = c = 0 in the paired table: McNemar p 1.0 and the odds-ratio reason "no discordant pairs (b = c = 0)".
- c = 0 with b > 0: odds ratio infinite (null in JSON) as stats.py.
- A level other than 0.95: every interval uses it; Wilson then uses the normal quantile of that level (stats.py
  `_z(level)`), at 0.95 the registered constant z 1.959963984540054.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats proportion` MUST accept exactly one count form through `--params` or a `--data FILE`
  object: single (`k`, `n`, optional `p0` default 0.5), paired table (`a`, `b`, `c`, `d`) or independent groups
  (`k1`, `n1`, `k2`, `n2`), on both studio hosts, without a song.
- **FR-002**: For the single form the result MUST hold estimate k / n, `wilson` [low, high], `clopper_pearson`
  [low, high], `binomial` (the stats.py binomial_exact output), `rule_of_three` (the stats.py output) and, with
  `mde_power`, `mde` {value, power, alpha, p0, n, note} (value: stats.py binomial_mde at `alpha`, default 0.05, rounded to six
  decimals as stats.py, note null; value null with the note "no test of size n can reject at this power" when stats.py returns None).
- **FR-003**: For the paired form the result MUST hold `mcnemar` {p, p_two_sided, p_greater, p_less, b, c,
  n_discordant} from stats.py mcnemar_exact (one call per alternative), `risk_difference` (stats.py paired_risk_difference row) and `odds_ratio` (stats.py
  mcnemar_odds_ratio row).
- **FR-004**: For the independent form the result MUST hold `risk_difference` (stats.py risk_difference row) and
  `fisher` (stats.py fisher_exact output on [[k1, n1 - k1], [k2, n2 - k2]]).
- **FR-005**: `alternative` (two-sided, greater, less; default two-sided) selects the top-level `p` from the test of
  the form (binomial, McNemar, Fisher), exactly as stats.py returns it, also when the input is not estimable (binomial
  without trials: null; McNemar without discordant pairs: 1.0; Fisher: its computed p); `level` (default 0.95) is passed to every interval.
- **FR-006**: Every number MUST equal its stats.py counterpart bit for bit on the primary platform; integer
  arithmetic MUST be exact (binomial coefficients, sums of them, powers of two) and every integer-to-float conversion
  and integer division correctly rounded as in Python; int and float types MUST match; NaN and infinities null.
- **FR-007**: The library MUST reproduce every case of the reference files exact_mcnemar, exact_binomial,
  fisher_exact, rule_of_three and wilson_ci (`core.r7_stats_proportion`).
- **FR-008**: `governance.r6_stats_parity` MUST compare the command with stats.py on every reference case of these
  methods and on synthetic cases (n = 0, k = 0, k = n, p0 0 and 1, large n with 64-bit overflowing coefficients,
  b = c = 0, c = 0, other levels, MDE reached and not), field by field, with a planted perturbation.
- **FR-009**: Counts MUST be JSON integers (booleans and integral floats such as 3.0 are refused). Negative or
  impossible counts (k > n, k1 > n1, k2 > n2), p0 outside [0, 1], unknown params, a missing or doubled count form,
  options of another form (p0, mde_power and alpha belong to the single form only), bad enums, a level, alpha or
  mde_power outside (0, 1) and a count or total above 10,000 (the exact-arithmetic bound of the command) MUST exit 2
  `studio.usage.params`; an unreadable or non-object `--data` file MUST exit 2 `studio.usage.data`. Inputs without a
  defined estimate MUST exit 0 with `estimable: false` and the stats.py reason: single n = 0 "no trials", paired
  a + b + c + d = 0 "no pairs", independent n1 = 0 or n2 = 0 "an arm is empty".
- **FR-010**: The command MUST be in the studio catalog for both hosts (closed params schema, result schema
  mg.stats.proportion/1, side effect read, exit codes 0, 1 and 2, executed examples), with catalog docs and the
  studio.py client wrapper regenerated by their generators.
- **FR-011**: (condition 9) every result key MUST appear in at least one committed capture from the real studio on
  synthetic input; the key-presence check of `cli.r7_stats_proportion` fails for a schema key no capture contains.
- **FR-012**: stats.py and its bindings MUST stay unchanged; the code stays in the Qt-free, network-free core and
  uses no standard-library random distribution.
- **FR-013**: (B1) an `mde_power` other than the registered POWER_TARGET 0.8 MUST be listed in an `overrides`
  object (name, registered value, value used), as MG-898 FR-011 requires for every registered constant.

### Key Entities

- **Proportion input**: one count form, p0, alternative, level, mde_power, alpha.
- **Proportion result** (mg.stats.proportion/1): form, estimable, reason, p, alternative, level and the per-form
  blocks of FR-002..FR-004.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the reference cases of the five methods pass in `core.r7_stats_proportion`.
- **SC-002**: 100% of compared fields are identical between the command and stats.py in
  `governance.r6_stats_parity`, and the planted perturbation is reported.
- **SC-003**: Both hosts match the committed captures, every result-schema key appears in a capture, every refusal
  exits 2.
- **SC-004**: A single-form call with MDE at n = 200 finishes in under 10 seconds on the development machine.
- **SC-005**: `ctest -R "^(core\.r7_stats_proportion|cli\.r7_stats_proportion|governance\.r6_stats_parity)$"` passes.

## Assumptions

- The MG-898 base and the MG-899 shared numerics (`_phi_inv`, `_z`, `_binom_cdf`, effect_row) are on the branch.
- Data enters through `--params` or `--data FILE` (`--input` is the song option; MG-898 decision D6).
- Only synthetic and planted inputs are used; never registered inputs or out/r6-holdout.
