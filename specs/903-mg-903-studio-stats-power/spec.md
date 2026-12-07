# Feature Specification: `studio stats power` (power, MDE, retrodesign and entry sizing)

**Feature Branch**: `feat/mg-903-905-stats-parity-2` (spec directory `903-mg-903-studio-stats-power`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-903, Round 7 group G7b (Stats parity II and re-binding), predecessor MG-902 (G7a, branch
feat/mg-898-902-stats-parity-1, pipelined start). Scope and acceptance: docs/lab/engineering/rounds/round7/round7-plan.md
section 6, MG-903; research conditions (a) (same computation, no bound method id without a validated function);
docs/lab/paper/v2/equivalence-checklist.md section 1. Replaces the power section of scripts/experiments/stats.py
(MG-705: `power_wilcoxon`, `power_sign`, `power_mcnemar`, `power_tost`, `power_binomial_less`, `wilson_halfwidth`,
`newcombe_halfwidth`, `spearman_halfwidth`, `retrodesign`, `design_effect`, `effective_n`, `n_for_power`, `mde`,
`binomial_mde`) and `size_entry` / `freeze_problem` (which freeze.py calls).

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): each question is answered with the recommended default and
recorded here as a reversible lead decision.

- Q: Do `reps` and `seed` given to the entry or units form also drive the searches? → A: Yes, exactly as stats.py:
  the searches use `search_reps = max(1000, reps // 5)` and the same seed (FR-001, FR-002).
- Q: Does a McNemar design with `search: true` return an MDE? → A: No; `mde` is null, as size_entry gives it, and
  `n_for_power` searches up to 2000 (FR-005).
- Q: Which McNemar alternatives are accepted in the design form? → A: `greater` (default, as stats.py), `less` and
  `two-sided`; any other string exits 2 (FR-004, FR-009).
- Q: What does the entry form echo as `entry`? → A: The normalized id stats.py prints (`E` + at least two digits, e.g.
  `E2` and `E-02` both give `E02`); the experiments file path is never echoed (FR-003, FR-012).
- Q: Are `n_for_power`/`mde` searches run for designs other than wilcoxon, sign and mcnemar? → A: No; `search: true`
  with another test exits 2, since stats.py defines no search for them (FR-005, FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Size a registered entry exactly as stats.py does (Priority: P1)

The freeze gate and an operator need the sizing of an experiment entry: from the entry's "Units, sample size and power
or precision" field, its kind (census, precision-only, wilcoxon_signed_rank, sign, mcnemar_exact or not_sized), n,
alpha, effect, the simulated power with its Monte Carlo SE, the n for power 0.8, the MDE at the frozen n, and the freeze
verdict (`freeze_problem`: refusal text or none), identical to `python -I scripts/experiments/stats.py E-NN --json`.

**Why this priority**: freeze.py refuses underpowered entries through this verdict; the mg_evidence freeze port
(MG-914) calls this code, so it must agree with stats.py on every entry before anything uses it.

**Independent Test**: `studio stats power --entry E02` (and every other entry of the experiments file) returns the
same sizing object and verdict as stats.py; the parity test compares them for all entries with searches off (as freeze
runs it) and for two sized entries with searches on.

**Acceptance Scenarios**:

1. **Given** the experiments file and an entry id `E02`, **When** `studio stats power --entry E02` runs, **Then**
   `result.sizing` equals `stats.size_entry(field)` plus `entry` and `freeze_problem`, key for key and bit for bit.
2. **Given** `"searches": false`, **When** the command runs, **Then** `n_for_power` and `mde` are null and no search
   is run, exactly as freeze.py's call.
3. **Given** an entry whose field text says "no inferential test", **Then** kind is `census` and `freeze_problem` is
   null.
4. **Given** a sized entry whose power is below 0.8, **Then** `freeze_problem` is the stats.py refusal text with the
   power printed to three decimals.

### User Story 2 - Size a design given directly (Priority: P1)

A script or the reference check has a design (test kind, n, effect, alpha, replications, seed, or proportions,
margin, standard error) and needs one power or precision figure, optionally with the n for power 0.8 and the MDE,
exactly as the stats.py function of that kind returns it.

**Why this priority**: the MG-705 reference cases (tests/r6/stats/power_reference.json) and entry scripts call these
functions directly; they must be reproduced before use.

**Independent Test**: core.r7_stats_power reproduces every case of power_reference.json within its stated tolerance and
equals stats.py bit for bit on the parity cases; cli.r7_stats_power compares real captures.

**Acceptance Scenarios**:

1. **Given** `{"design": {"test": "wilcoxon", "n": 12, "effect": 0.6}}`, **When** the command runs, **Then**
   `result.row` equals `stats.power_wilcoxon(12, 0.6)` (power, mc_se, reps, test, n, effect, prob_positive, alpha,
   seed).
2. **Given** `{"design": {"test": "mcnemar", "n": 40, "p_b": 0.3, "p_c": 0.1}}`, **Then** `row` equals
   `stats.power_mcnemar(40, 0.3, 0.1)`.
3. **Given** `{"design": {"test": "retrodesign", "true_effect": 0.2, "se": 0.1}}`, **Then** `row` equals
   `stats.retrodesign(0.2, 0.1)`; a zero true effect gives `type_m` null (infinite in stats.py).
4. **Given** a simulated design with `"search": true`, **Then** `n_for_power` and `mde` equal stats.py's
   `n_for_power` and `mde` over the same function with the same replications and seed.

### User Story 3 - Refuse what cannot be sized (Priority: P2)

A caller passes an unknown test, a non-integer n, an effect that is not a finite number, an unknown entry id or an
unreadable experiments file. The command refuses with exit 2 and a usage error naming the problem and writes nothing.

**Why this priority**: a guessed design would give a freeze verdict nobody registered.

**Independent Test**: refusal cases of cli.r7_stats_power exit 2 on both hosts.

**Acceptance Scenarios**:

1. **Given** `--entry E-x`, **Then** exit 2 with the stats.py message "entry id ... is not E-NN".
2. **Given** `--entry E99` absent from the file, **Then** exit 2 "no entry E99".
3. **Given** `{"design": {"test": "ttest", "n": 10}}`, **Then** exit 2.

### Edge Cases

- `precision-only` without a target half-width: sized as unlabelled and `label_problem` set, as stats.py.
- No `n = <digits>` in the field: `problem: "no n found"`.
- No alpha stated: alpha 0.05 and `alpha_default: true`.
- A declared cluster size m > 1: `cluster_size`, `icc` (DEFAULT_ICC when none) and `effective_n` (floor with the
  1e-9 guard, at least 2) as stats.py.
- McNemar without p_b and p_c: `not_sized` with the stats.py problem text.
- A McNemar n search whose binomial coefficient is too large for a float raises in stats.py ("int too large to convert
  to float"); the command exits 1 `studio.stats.oracle_error` with that text, never a value stats.py does not give.
- `spearman_halfwidth` with n <= 3: NaN in stats.py, null here.
- A simulated design whose Wilcoxon critical value does not exist (n too small): power 0 as stats.py (draws still
  taken).
- Text whitespace is collapsed as Python `" ".join(t.split())`; ASCII and the Unicode space separators count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats power` MUST accept exactly one of three forms: entry (`--entry Exx` with an optional
  `--experiments FILE`, default docs/lab/round6/experiments-r6.md relative to the working directory), units text
  (`units_text`: the field text) or design (`design`: an object with `test` and that test's arguments), plus
  `searches` (boolean, default true; entry and units forms), `reps` and `seed` (defaults POWER_REPS and POWER_SEED).
- **FR-002**: The entry and units forms MUST return `sizing` equal to `stats.size_entry(text, reps, seed, searches)`
  with `freeze_problem` equal to `stats.freeze_problem(sizing)` (and `entry` in the entry form), every key and value as
  stats.py, None as null.
- **FR-003**: The entry form MUST read the field "Units, sample size and power or precision" of the `## Exx` section
  as freeze.py's `entry_texts` and field pattern do (CRLF read as LF), and accept the id forms stats.py accepts
  (`E2`, `E-02`, `e02`).
- **FR-004**: The design form MUST support the tests wilcoxon, sign (simulated), mcnemar, tost, binomial_less,
  binomial_mde, wilson_halfwidth, newcombe_halfwidth, spearman_halfwidth, retrodesign, design_effect and effective_n,
  each returning `row` equal to its stats.py function with the stats.py defaults (alpha 0.05, reps 10000, seed
  20261203, z 1.959963984540054, level 0.95, icc 0.3). Functions that return a bare number in stats.py
  (binomial_less, binomial_mde, the three halfwidths, design_effect, effective_n) give `row` = {"value": x}. The
  top-level `reps` and `seed` apply to the simulated tests (wilcoxon, sign) and are refused with any other design.
- **FR-005**: For wilcoxon and sign designs with `search: true` the result MUST add `n_for_power` (n_max 1000, as
  size_entry) and `mde` (bisection on [0, 5], tol 0.005), each over the same function, replications and seed; for
  mcnemar `n_for_power` with n_max 2000 and `mde` null. `search: true` with any other test exits 2. McNemar takes
  `alternative` greater (default), less or two-sided.
- **FR-006**: Simulated power MUST draw from the Python random.Random port of MG-898 (gauss as CPython 3.12) so that
  every result equals stats.py bit for bit on the primary platform.
- **FR-007**: The library MUST reproduce every case of tests/r6/stats/power_reference.json within the case tolerance
  (exact cases 0.01 or their own, simulated cases three combined Monte Carlo SEs) (`core.r7_stats_power`).
- **FR-008**: `governance.r6_stats_parity` MUST compare the command with stats.py on every reference case of the power
  section, on synthetic designs of every test (edge values included), on `size_entry` for every entry of the
  experiments file with searches off (verdict and every field), and on two sized entries with searches on.
- **FR-009**: Refusals exit 2 (`studio.usage.params`, `studio.usage.data` for an unreadable experiments file): none
  or several forms, unknown params, unknown test, n not an integer >= 1 (>= 0 for binomial_mde), effect or rate not a
  finite number, a design argument the test does not take, reps < 1, seed < 0, bad entry id ("entry id 'X' is not E-NN"), missing entry ("no entry Exx"). A
  stats.py exception (overflow) exits 1 `studio.stats.oracle_error` with the stats.py text.
- **FR-010**: Overrides: `reps` and `seed` other than POWER_REPS and POWER_SEED MUST be listed in the result's
  `overrides` object (registered, given), as MG-898 FR-011 requires.
- **FR-011**: The command MUST be in the studio catalog for both hosts (closed params schema, result schema, side
  effect read, no song, exit codes 0/1/2, executed examples), with catalog docs, action audit and generated client
  regenerated by their generators; condition 9: every result-schema key appears in a committed real capture.
- **FR-013**: Evidence: the ctest logs of the tests named in SC-004 in the gate run, and an equivalence log
  `specs/903-mg-903-studio-stats-power/equivalence-log.md` listing each ported stats.py function with its new command
  and the test that proves equality (the experiments-path-map rows research commits, condition (a)).
- **FR-012**: stats.py, freeze.py and their bindings stay unchanged (stats.py is the oracle until MG-905); the code
  is Qt-free and network-free; output is canonical JSON with no clock, host or absolute path.

### Key Entities

- **Sizing** (stats.py size_entry): kind, text, target_power, and by kind n, alpha, alpha_default, effect,
  prob_positive, power, mc_se, reps, seed, search_reps, n_for_power, mde, p_b, p_c, cluster_size, icc, effective_n,
  half_width, problem, label_problem.
- **Design row**: the stats.py function output of the design's test.
- **Power result** (schema mg.stats.power/1): `form` (entry, units or design), `sizing` and `freeze_problem` (entry
  and units forms, plus `entry`), or `test`, `row`, `n_for_power`, `mde` (design form), and `overrides`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the power_reference.json cases pass.
- **SC-002**: 100% of compared fields are identical between the command and stats.py in the parity test, including the
  freeze verdict of every entry of the experiments file; a planted perturbation is reported.
- **SC-003**: Sizing one entry with searches on finishes in under 30 seconds on the development machine.
- **SC-004**: `ctest -R "^(core\.r7_stats_power|cli\.r7_stats_power|governance\.r6_stats_power|governance\.r6_stats_parity)$"`
  passes.

## Assumptions

- `--entry` reads the entry text only (the experiments file is entry text, not a registered evaluation input); no
  frozen hash is checked here (freeze checks stay in freeze.py and MG-914).
- `--design D` of the plan is the `design` param (inline through `--params` or from `--data FILE`), as the MG-898
  decision for every stats command.
- Unicode case folding beyond ASCII is not applied to the text before matching; the patterns stats.py searches are
  ASCII, and the parity test over every entry proves the same results.
- Synthetic and dev inputs only; no registered evaluation input or holdout is read.
