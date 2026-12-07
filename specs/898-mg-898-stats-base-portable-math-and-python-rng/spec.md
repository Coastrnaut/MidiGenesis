# Feature Specification: Experiment statistics base (Python-equal math, float printing, random streams, draw order)

**Feature Branch**: `feat/mg-898-902-stats-parity-1` (spec directory `898-mg-898-stats-base-portable-math-and-python-rng`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-898, Round 7 group G7a (Stats parity I), engineering amendment round7pre1206. Owner 2026-12-06 ("change
of plans, i want to execute all of round 7 before running the freeze and experiments"; "Yes, amend both", CLAUDE.md
e912ef9cf) and the owner answer Q1 to the inventory: stats.py is ported to C++ (option A), stats.py stays the parity
oracle until `governance.r6_stats_parity` covers every method, and no bound method id is ever without a validated
function. This feature is the determinism base that every `studio stats` command of MG-899..MG-905 uses. Scope and
acceptance: docs/lab/engineering/rounds/round7/round7-plan.md section 6, MG-898; research conditions (a), (c) and the
draw-order rule of (f); docs/lab/paper/v2/equivalence-checklist.md section 1 condition 7.

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): each question is answered with the recommended default and
recorded here as a reversible lead decision.

- Q: How are the pinned expected values produced, given the rule that tooling is C++? → A: By one short generator
  `tests/r6/stats/r7/make_pins.py` that imports only stats.py, `math` and `random` (the parity oracle side, like the
  existing tests/r6/stats/stats_reference.py); its output is committed and `governance.r6_stats_parity` re-derives
  every pin from stats.py, so a stale pin fails (FR-009).
- Q: What does the bit-equality test do on a platform other than Windows x64? → A: It checks bit equality on the
  primary platform; elsewhere it checks the reproduction-rules Track B log/exp tolerance (1e-7 absolute, relative for
  large magnitudes) and prints the number of last-bit differences as a library difference, never as a pass of
  bit equality (FR-001).
- Q: How are non-finite numbers written in JSON? → A: As null, as stats.py's `_clean` and the existing JSON writer do;
  the C++ functions themselves keep NaN and infinities (Edge Cases).
- Q: What does a stats command do when a caller passes a value other than the registered constant (for example
  `--resamples 999`)? → A: It computes with the given value and writes an `overrides` object (name, registered value,
  given value) into its result, so `mg_evidence result check` can reject it as a registered result (research blocker
  B1); `studio stats describe` is the one source of the registered values (FR-007, FR-011).
- Q: Are the draw-order pins taken through the full bootstrap functions? → A: In MG-898 through the shared draw
  routines on the MG-721 fixtures; MG-902 extends `core.r7_stats_draw_order` through the bootstrap and permutation
  functions themselves (BCa included) with the same pins (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The C++ statistics port computes with the same numbers as stats.py (Priority: P1)

The engineer porting stats.py (MG-899..MG-905) needs elementary functions, sums and float printing that give exactly
the values the Python oracle gives, so that a ported method can be compared with stats.py bit for bit instead of
within a tolerance.

**Why this priority**: Every later stats feature and every migrated entry depends on it; without it the Track C
equivalence (byte-identical result.json) cannot hold.

**Independent Test**: The pinned tables (2,000 arguments per function, the summation vectors and the float-printing
table, all produced once from the Python oracle) are compared with the C++ base by `core.r7_stats_portable_math`.

**Acceptance Scenarios**:

1. **Given** the pinned table of 2,000 arguments for exp, erfc and lgamma written by the oracle, **When**
   `core.r7_stats_portable_math` runs on the Windows build, **Then** every C++ value has the same 64 bits as Python's.
2. **Given** pinned summation vectors (mixed magnitudes, cancellation, negative zero, an infinity), **When** the C++
   Python-sum runs, **Then** each total equals Python 3.12 `sum()` bit for bit, and the plain left-to-right sum used
   by `stats.mean` stays separate and equal to Python's loop.
3. **Given** the pinned float-printing table (integers, powers of ten at both notation switch points, subnormals, the
   largest double, negative zero, values whose shortest form has 17 digits), **When** the C++ printer formats them,
   **Then** each string equals Python `repr` and `format(x, "g")`.

---

### User Story 2 - Random draws come in the same order as stats.py (Priority: P1)

The engineer needs the bootstrap, cluster bootstrap and permutation draws of the C++ port to consume random numbers in
the same order, from the same generators, as stats.py, so that resampled intervals and p values are byte-identical.

**Why this priority**: Research's draw-order condition: before any entry migrates, the first 1,000 resampling indices
must match on an MG-721 fixture.

**Independent Test**: `core.r7_stats_python_rng` compares the Python random.Random port with pinned draws;
`core.r7_stats_draw_order` compares the first 1,000 resampling indices with pins taken from stats.py.

**Acceptance Scenarios**:

1. **Given** seeds 0, 1 and 20261203, **When** the C++ port of random.Random draws 10,000 values each of `random()`,
   `getrandbits(32)`, `_randbelow(1000)` and `gauss(0, 1)`, **Then** each sequence equals the pinned Python sequence
   (sha256 of the repr lines, plus the first values literally for diagnosis).
2. **Given** the units of the MG-721 percentile bootstrap fixture (`tests/r6/stats/reference/percentile_bootstrap_ci.json`)
   and the clusters of the cluster bootstrap fixture, **When** the C++ resampling routine draws with the stats.py seed
   20261203, **Then** the first 1,000 drawn indices (cluster index, then unit indices inside each drawn cluster) equal
   those stats.py draws.
3. **Given** 20 non-zero planted differences (above the exact-enumeration limit of 16), **When** the C++ permutation
   flip draws run with seed 20261203, **Then** the first 1,000 flip decisions equal those of stats.py.

---

### User Story 3 - One source for the registered statistical constants (Priority: P2)

A migrated entry's thin script, the residual Python tests and research need one place to read the registered
constants of the statistics module (bootstrap resamples and seed, exact limit, permutation limits, power reps and
seed, tolerances, coverage target, validated method ids), instead of copies (research blocker B1).

**Why this priority**: Prevents silent constant drift once the analysis is C++; needed before the first migration.

**Independent Test**: `studio stats describe --json` on both studio hosts prints the constants; the governance parity
test checks each value against stats.py.

**Acceptance Scenarios**:

1. **Given** either studio host, **When** `studio stats describe --json` runs, **Then** the envelope is
   `mg.studio.cli/1` with `ok` true, exit 0, and the result lists every constant with the value stats.py has.
2. **Given** an extra argument (`studio stats describe extra`), **When** it runs, **Then** it exits 2 with a
   `studio.usage.*` code.

---

### User Story 4 - No standard-library random distribution in the port (Priority: P2)

Research's determinism criterion (3): the port resamples only with its own specified generators, never with a
standard-library distribution whose output is implementation-defined.

**Independent Test**: `governance.r7_stats_no_std_distributions` passes on the tree and fails on a planted file.

**Acceptance Scenarios**:

1. **Given** the source tree, **When** the check scans `src/analysis/experiment_stats*` and
   `include/midigenesis/analysis/experiment_stats*`, **Then** it reports no standard-library distribution, engine,
   `random_device`, `rand()`, `shuffle` or `sample` use and passes.
2. **Given** a planted copy containing `std::normal_distribution`, **When** the check scans it, **Then** it fails and
   names the file and line.

### Edge Cases

- lgamma at non-positive integers (pole: +inf), at 1 and 2 (exactly 0), below 1e-20 and at negative non-integers
  (reflection) behaves as CPython's.
- erfc of NaN is NaN; erfc of large positive arguments underflows to 0 as the C library does.
- Python-sum of an empty list is the integer 0; a list whose compensation term is not finite keeps the plain total.
- `repr` of NaN is `nan`, of infinities `inf` / `-inf`, of -0.0 `-0.0`; JSON output writes non-finite numbers as null
  (stats.py `_clean`).
- `random.Random` seeded with 0 uses the key [0]; seeds up to 2^64 - 1 use two 32-bit key words; negative seeds use the
  absolute value.
- A one-item list takes no random number in `_draw` (stats.py rule).
- `_randbelow(0)` is refused, as Python raises.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The base MUST provide exp, erfc and lgamma whose results equal CPython 3.12's `math.exp`, `math.erfc`
  and `math.lgamma` bit for bit on the primary platform (Windows x64, dynamic C runtime), on a pinned table of 2,000
  arguments per function produced by the oracle; the same holds for the other elementary functions stats.py calls
  (log, log1p, sqrt, pow, atanh, tanh, sin, cos), which go through the same single entry point.
- **FR-002**: The base MUST provide a summation equal to CPython 3.12 `sum()` over floats (compensated, with its
  integer start and final-correction rules) and keep the plain left-to-right sum separate for the places stats.py loops
  by hand.
- **FR-003**: The base MUST format floats as Python `repr` (shortest round-trip digits, Python's switch to exponent
  notation, two-digit exponents) and as `format(x, "g")`, using the one fixed shortest round-trip formatter; every JSON
  float the stats commands write goes through the one fixed formatter.
- **FR-004**: The base MUST provide an exact port of Python's `random.Random` (MT19937 seeded from an integer by
  `init_by_array`, `getrandbits`, `_randbelow`, `random`, `randrange`, `gauss` with its cached second value, and
  `sample`), giving the same sequences as CPython 3.12 for the same seed.
- **FR-005**: The base MUST provide stats.py's resampling routines: the one draw of n items with replacement (`_draw`,
  no random number for one item) and the two-stage cluster draw, using the existing xoshiro256** RandomStream, with the
  same seeding, the same number of draws per resample and the same index mapping as stats.py; and the permutation flip
  draw from the random.Random port.
- **FR-006**: The port MUST NOT use any standard-library random distribution or engine; `governance.r7_stats_no_std_distributions`
  enforces this on `src/analysis/experiment_stats*` and its headers and catches one planted violation.
- **FR-007**: `studio stats describe` MUST print the registered constants and validated method ids of the statistics
  module (values equal to stats.py), in the `mg.studio.cli/1` envelope on both studio hosts, registered in the studio
  catalog with a closed parameter schema, a result schema, side effect `read`, examples and the studio exit-code table;
  the command catalog page and the generated studio client wrapper are regenerated through their generators.
- **FR-008**: All new code MUST be in Qt-free mg_core (`src/analysis`, `src/core`), be built with -ffp-contract=off on
  GCC/Clang and without fast-math or -march=native, read no clock, host or absolute path, and use only seeded draws.
- **FR-009**: Pins MUST be produced from the Python oracle only on development, synthetic or MG-721 fixture inputs,
  never from registered evaluation inputs or out/r6-holdout; the governance parity test re-derives every pin from
  stats.py so a stale pin fails.
- **FR-010**: stats.py and its bindings in validated_methods.json MUST stay unchanged (it remains the parity oracle
  until MG-905).
- **FR-011**: Every stats command MUST write an `overrides` object into its result when a registered constant is
  given a different value on the command line (the key is absent when nothing differs).
- **FR-012**: (equivalence-checklist section 1, condition 9, real-shaped inputs) every result key a stats command
  emits MUST appear in at least one output captured from the real studio host on a development or synthetic input and
  committed as a fixture; a key-presence test fails when a key named in the command's catalog result schema (or read
  by a consumer test) is absent from every real captured output. Hand-planted outputs never stand in for real ones.


### Key Entities

- **Pinned table**: oracle-produced expected values (bit patterns as hex, or sha256 of repr lines) with the argument
  generation rule, committed under tests/r6/stats/r7/.
- **Registered constant**: a named value of the statistics module (for example BOOTSTRAP_RESAMPLES = 10000) with its
  stats.py source name.
- **Draw-order record**: the first 1,000 indices or flip decisions a resampling method draws for a fixture and seed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6,000 of 6,000 pinned function values (2,000 each for exp, erfc, lgamma) are bit-identical to Python.
- **SC-002**: 12 of 12 pinned random sequences (4 draw kinds x 3 seeds, 10,000 draws each) match Python exactly.
- **SC-003**: 3 of 3 draw-order records (percentile units, cluster two-stage, permutation flips) match stats.py on the
  first 1,000 draws.
- **SC-004**: Every pinned summation and float-printing case matches Python (0 differences).
- **SC-005**: `ctest -R "^(core\.r7_stats_portable_math|core\.r7_stats_python_rng|core\.r7_stats_draw_order|governance\.r7_stats_no_std_distributions)$"`
  (the round7-plan acceptance set) and `cli.r7_stats_describe` and `governance.r6_stats_parity` pass, the Qt-free link check passes and the full Release suite stays green.

## Assumptions

- The primary platform's results are the reference: CPython on Windows calls the system C runtime (ucrtbase) for exp,
  erfc, log, log1p, pow, sin, cos, tanh and atanh, and its own Lanczos routine for lgamma; the base therefore calls the
  same C runtime functions (dynamic runtime, the project default) and ports CPython's lgamma. Measured 2026-12-07 on
  3,000 arguments: the C runtime exp is not correctly rounded (82 of 20,000 differ from the correctly rounded value), so
  a C-runtime-independent implementation could not equal Python bit for bit; on Linux the same calls go to that
  platform's library and differences fall under the Track B log/exp tolerance (reproduction-rules.md section 2).
- Python 3.12 is the oracle version (scripts run with `python -I`).
- MG-898 adds no statistical method; methods arrive in MG-899..MG-905.
