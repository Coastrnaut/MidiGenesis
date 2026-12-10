# Feature Specification: MG-1129 Newcombe paired interval, method-8 label and a true method-10 function

**Feature Branch**: `round8/mg-1129-newcombe`

**Created**: 2026-12-10

**Status**: Draft

**Ledger**: MG-1129 (Round 8 pending ledger on round8/integ-next, spec_path
`specs/1129-mg-1129-newcombe-paired-method-10`). The first bind attempt on 2026-12-10 (about 11:40 EST) refused because
the id was not yet allocated, so the folder was written as `specs/1129-mg-1129-newcombe-method-10`. After the allocation
was merged, `mg_ledger bind MG-1129` succeeded at 12:27 EST (started.json) and the folder was moved to the ledger's path.

**Input**: research rulings §36 and its §38 update (research/paper ae0957488 and 1ce3c3877,
`docs/lab/research-review-audit/rulings-2026-12-10.md`; check note `agents-1210b/b11-newcombe-method10-check.md`).
Primary source: Newcombe RG, Improved confidence intervals for the difference between binomial proportions based on
paired data, Statistics in Medicine 1998;17:2635-2650, p. 2639 (method definitions) and Table III (pp. 2641-2642).

## Background

The paired score interval in the experiment statistics package (Python reference and its C++ port) computes Newcombe's
**method 8** (plain phi) while its documentation calls it **method 10**. Newcombe's method 10 is method 8 with the phi
numerator eh - fg replaced by max(eh - fg - n/2, 0) when eh > fg (cells e both, f first only, g second only, h
neither; n = e + f + g + h); when eh <= fg the numerator is unchanged, and phi is 0 only when the margin product
(e+f)(g+h)(e+g)(f+h) is 0. Research ruled (§36.4) that the existing function keeps its numbers (frozen parity, RC1
reported as computed), is relabelled method 8, and a separate method-10 function is added with published goldens.
The Round 8 statistics oracle repeats the plain formula under the method-10 label (§38), so it cannot check method 10.

In this repository the package's cells are named a (both), b (arm 1 only), c (arm 2 only), d (neither), so e = a,
f = b, g = c, h = d and eh - fg = ad - bc.

## Clarifications

### Session 2026-12-10

Autonomous run (CLAUDE.md "never stop a run to ask"): each answer is the recommended default, a reversible lead decision.

- Q: Does the proportion command echo the `newcombe_method` option in its output? → A: No; only the risk_difference row's method id changes (`newcombe_paired_score_m10`), so an absent or 8 option gives the old bytes.
- Q: What type does `newcombe_method` accept? → A: A JSON integer (command) or Python int (not bool) equal to 8 or 10; 8.0, "10", 9 and true are refused.
- Q: Which tolerance do the exact goldens use? → A: Relative 1e-12 against the 60-digit values (absolute 1e-15 where the expected value is 0); printed Table III values are checked by rounding to four decimals.
- Q: Which Table III row is excluded from the printed-digit check? → A: The method-10 lower limit of (1, 97, 1, 1) (b11 print slip); its other three printed values are checked.
- Q: May the oracle's two paired methods share code inside the oracle? → A: Yes, one oracle helper with a corrected flag; the oracle still shares no code with the product (PROTOCOL independence rule).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Analyst computes a true method-10 paired interval (Priority: P1)

A research analyst running a post-RC1 analysis (T1b, RR, O, the 400 USD study) needs Newcombe's method-10 paired
interval, as their protocols name it, with method 8 beside it as a sensitivity row.

**Why this priority**: every post-RC1 paired-proportion interval depends on it (§36.2); without it the protocols'
golden check fails.

**Independent Test**: call the new method-10 function on the published Table III rows and compare with the printed
four-digit limits and the exact (60-digit) goldens.

**Acceptance Scenarios**:

1. **Given** the table (20, 12, 2, 16) at 95%, **When** the method-10 function runs, **Then** the interval is
   0.0562 to 0.3292 (exact 0.056156424841748 to 0.329206995400141), and method 8 gives 0.0618 to 0.3242.
2. **Given** (35, 14, 0, 1), (1, 98, 0, 1) or (27, 0, 0, 27), **When** method 10 runs, **Then** it reproduces the
   Table III method-10 limits (0.1461, 0.4175; 0.9171, 0.9916; -0.0351, 0.0351), which differ from method 8.
3. **Given** a margin-zero table (54, 0, 0, 0) or (0, 30, 0, 0), **When** either method runs, **Then** phi is 0 and
   both give -0.0664, 0.0664 and 0.8395, 1.0.
4. **Given** the negative-phi table (2, 97, 1, 0), **When** method 10 runs, **Then** phi is used as computed
   (-0.5715, no correction) and the interval equals method 8's (0.8721, 0.9854).

### User Story 2 - Existing callers keep their numbers and say method 8 (Priority: P1)

An operator re-running a registered or frozen analysis, or reading a recorded RC1 output, gets byte-identical output
from every existing call, and every document that names the existing function's method says method 8.

**Why this priority**: frozen parity and RC1 records must not move (§36.1, §36.4).

**Independent Test**: the existing parity suites and recorded captures stay green with no capture rewritten; a text
search finds no "method 10" attached to the paired function.

**Acceptance Scenarios**:

1. **Given** any existing call of the paired function, the paired TOST or the paired form of the statistics proportion
   command without the new option, **When** it runs, **Then** its output is byte-identical to the output before this
   feature.
2. **Given** the function documentation, the command description and the experiments README, **When** read, **Then**
   they name the existing paired interval Newcombe method 8 (plain phi).

### User Story 3 - Opt-in method 10 for callers (Priority: P2)

An analyst asks the paired TOST and the paired form of the statistics proportion command for method 10 explicitly.

**Why this priority**: the post-RC1 protocols use paired TOST and the command; method 10 must be reachable without
changing defaults.

**Independent Test**: call both with the method option set to 10 and compare with the method-10 function; call them
with 8 or no option and compare with the old output.

**Acceptance Scenarios**:

1. **Given** the option `newcombe_method` = 10, **When** the paired proportion command or paired TOST runs, **Then** its
   interval rows come from method 10 and the row's method id says so (`newcombe_paired_score_m10`,
   `newcombe_paired_score_m10_tost`).
2. **Given** the option set to 8, **When** they run, **Then** the output equals the output with the option absent.
3. **Given** the option set to any other value (9, "10", 10.5) or given with a non-paired form, **When** they run,
   **Then** the call is refused with a usage error (command) or a ValueError (Python) naming the option; the command
   also refuses the option with the single or independent form.

### User Story 4 - Tests and the oracle catch a method mix-up (Priority: P1)

A maintainer who swaps method 8 for method 10 (or the reverse) anywhere sees a failing test.

**Independent Test**: plant the swap (plain phi inside the method-10 function, or the correction inside the method-8
function) and run the effects test, the oracle contract and both parity suites.

**Acceptance Scenarios**:

1. **Given** the effects test's hand computation, **When** it checks both functions on tables where methods 8 and 10
   differ, **Then** a swap fails it.
2. **Given** the Round 8 oracle, **When** its `newcombe_paired_score` method is checked against its goldens, **Then** it
   computes corrected phi (method 10) and the goldens are the §36 set; a separate oracle method
   `newcombe_paired_score_m8` (plain phi) covers the unchanged product function in the three-way parity.

### Edge Cases

- n = 0: both functions return the undefined row (estimate and limits NaN, reason "no pairs"), as today.
- eh - fg > 0 but below n/2: the corrected numerator floors at 0, so phi = 0 (row (1, 98, 0, 1)).
- eh = fg: no correction (the rule applies only when eh > fg), phi = 0.
- Limits outside [-1, 1]: the existing clamp is kept for both functions (Newcombe: only methods 1 and 2 can leave it).
- (1, 97, 1, 1): Table III prints the method-10 lower limit 0.8736 against a computed 0.873672 (likely a print slip,
  b11); it is not used as a golden.
- Level other than 95%: both functions take the level; the §36 goldens are at 95%, T1's 90% interval
  (34, 20, 1, 5) -> 0.203371 to 0.422641 is a second method-10 check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The existing paired interval (`paired_risk_difference` in the experiments statistics package and its C++
  port) MUST keep its numbers, its method id `newcombe_paired_score` and every output field unchanged; its
  documentation MUST call it Newcombe 1998 method 8 (plain phi).
- **FR-002**: A separate method-10 function (`paired_risk_difference_m10` in the Python package and its C++ port in the
  Qt-free core) MUST compute Newcombe method 10: phi numerator max(ad - bc - n/2, 0) when ad > bc, ad - bc otherwise,
  phi 0 when the margin product is 0; same row shape as the method-8 function (effect `paired_risk_difference`, method
  id `newcombe_paired_score_m10`, fields phi and discordant), same n = 0 row and clamp.
- **FR-003**: Tests MUST check both functions against the published Table III rows (four printed digits) and the
  exact goldens of the §36 set: (20,12,2,16), (35,14,0,1), (1,98,0,1), (27,0,0,27), (54,0,0,0), (0,30,0,0),
  (2,97,1,0), computed independently in exact rational arithmetic with 60-digit square roots, plus one non-95% check
  (T1's (34,20,1,5) at 90%: method 10 0.203371 to 0.422641, method 8 0.207473 to 0.419933, rulings §36.3).
- **FR-004**: The effects test's hand computation MUST compute both phi forms independently and check each function
  against its own form on tables where they differ, so a method-8/10 mix-up fails.
- **FR-005**: The Round 8 statistics oracle's `newcombe_paired_score` MUST compute corrected phi (method 10); its goldens
  MUST be replaced with the §36 set (plus the n = 0 case); a new oracle method `newcombe_paired_score_m8` (plain phi)
  with its own goldens MUST cover the unchanged product function in the three-way parity; the oracle stays written from
  the paper, sharing no code with the product. The oracle names follow the paper and ruling §38 (the oracle's
  `newcombe_paired_score` is the method-10 check), while the product id `newcombe_paired_score` stays method 8 for byte
  identity (FR-001); the parity rows map product method 8 to `newcombe_paired_score_m8` and product method 10 to
  `newcombe_paired_score`, and PROTOCOL.md states this mapping.
- **FR-006**: The paired TOST (`tost_paired_proportions`) and the paired form of `studio stats proportion` MUST accept an
  optional `newcombe_method` (8 default, or 10); absent or 8 gives byte-identical output; 10 routes to the method-10
  function; any other value is refused.
- **FR-007**: The experiments README MUST describe `paired_risk_difference` as method 8 (plain phi) and name the
  method-10 function.
- **FR-008**: The C++ method-10 function MUST equal the Python one on every compared field through the existing
  Python/C++ parity test (`governance.r6_stats_parity`, proportion cases with `newcombe_method` 10) and through the
  native three-way parity (`governance.r6_stats_parity_native`).
- **FR-009**: No frozen binary, registered script, RC1 output, recorded capture or rc1-exec worktree is changed;
  registered and validated-method lists are not changed.

### Key Entities

- **Paired 2 x 2 table**: counts a, b, c, d (>= 0); n = a + b + c + d.
- **Paired effect row**: effect, estimate, interval, level, method, n_units, n_clusters, zeros, phi, discordant.
- **Golden case**: table, level, expected limits and phi, tolerance, derivation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The method-10 function reproduces all 7 §36 golden tables to 1e-12 relative (exact goldens) and to the
  printed four digits of Table III; method 8 reproduces all 18 printed method-8 rows.
- **SC-002**: 0 changed bytes in every existing default output (existing parity captures and parity suites pass with no
  capture rewritten).
- **SC-003**: A planted swap of the two phi forms makes at least one test fail in each of: the effects test, the oracle
  contract, the Python/C++ parity.
- **SC-004**: 0 occurrences of "method 10" describing the plain-phi paired function in the package, its port, the
  command description and the README.

## Assumptions

- The method id `newcombe_paired_score` names no method number, so it is kept (changing it would change recorded
  outputs); the label fix is in documentation and descriptions (lead decision, reversible).
- Callers keep method 8 by default and get method 10 behind an explicit option (brief item 6, "label them method 8, or
  route them to method 10 behind defaults-identity": both, defaults unchanged).
- Research's text corrections in docs/lab (rev-redteam-fix-log-b.md, r8-oracle-protocol-review-2.md) are research-owned
  and out of scope.
- The validated-methods list keeps Newcombe intervals as not validated for registered entries; no registry change.
