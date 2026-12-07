# Feature Specification: `studio stats validate`, coverage simulation and the re-binding of every MG-714 and MG-721 method id

**Feature Branch**: `feat/mg-903-905-stats-parity-2` (spec directory `905-mg-905-studio-stats-validate-and-rebind`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-905, Round 7 group G7b, predecessors MG-903 and MG-904 (same branch) and G7a (MG-898..902). Scope and
acceptance: docs/lab/engineering/rounds/round7/round7-plan.md section 6, MG-905; owner answer Q1 (stats.py ported,
Python kept as the parity oracle until `governance.r6_stats_parity` covers every method, no window in which a bound
method id has no validated function, every MG-714/MG-721 method re-validated and re-bound with a deviation entry);
inventory risk row "Validated-method registry" (python-to-cpp-inventory.md) and risk R3 of the plan;
docs/lab/paper/v2/equivalence-checklist.md section 1 condition 7. Replaces `check_reference`, `REFERENCE_CALLS`, the
coverage simulation (`sim_cells`, `sim_replication`, `coverage`, `min_validated_clusters`, `summarise_simulation`,
`run_simulation`), `validated_methods` and `validate_main` of scripts/experiments/stats.py.

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md "never stop a run to ask"): recommended defaults, recorded as reversible lead decisions.

- Q: How is a case that throws reported when the C++ cannot reproduce the Python exception message? → A: The case
  fails with "<case>: <PythonType>: <message>" using the Python type name stats.py would raise (ValueError,
  ZeroDivisionError, OverflowError, KeyError, TypeError) and the C++ message; the parity test compares status and
  failure count for such cases, and the full text only for expectation failures (`<key> = <repr>, expected <repr>
  (tolerance <g>)`), whose formatting is ported exactly. No committed reference case throws.
- Q: Does a CTest run the full coverage simulation? → A: Yes, `core.r7_stats_validate` runs the reference check and
  the full simulation (4 threads) and compares the record bytes with the committed one; TIMEOUT 900 (SC-003 keeps it
  under 5 minutes).
- Q: What name does the binding record for a C++ function? → A: The qualified C++ name (`mg::xstats::<function>`)
  in `function`, the command words (`studio stats <command>`) in `command` and the stats.py function name in
  `oracle` (FR-004).
- Q: What reason does each deviation entry carry? → A: One fixed text for every id: "MG-905 re-binding (Round 7 Q1
  option A): the C++ port reproduces the reference file exactly (core.r7_stats_validate) and equals stats.py on every
  parity case (governance.r6_stats_parity); stats.py stays the parity oracle", date 2026-12-07 (FR-004).
- Q: In which order are the switch and its guards committed? → A: One commit holds the regenerated
  validated_methods.json, governance.r7_stats_binding and the test_validation.py change, after the commit that adds
  `studio stats validate` and core.r7_stats_validate (green); no intermediate commit has a partly re-bound file (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-validate every method id against its reference file with the C++ functions (Priority: P1)

The runner's method gate reads scripts/experiments/validated_methods.json. Before the C++ statistics are used, every
method id (the 20 ids of stats.py VALIDATED_METHODS: the MG-721 ids and the MG-714 additions sign_test and
permutation_test) must pass its reference file tests/r6/stats/reference/<id>.json with the C++ function, under the same
tolerances (1e-6 closed form, 0.01 resampled, the exact-distribution mass check) and the same failure texts as
stats.py's `check_reference`.

**Why this priority**: condition (a): the C++ port reproduces the MG-721 validation fixtures with the same method ids
before use.

**Independent Test**: `studio stats validate` returns a document whose 20 methods are all `validated` with the stats.py
case counts; a planted wrong reference value marks that id failed with the stats.py failure text.

**Acceptance Scenarios**:

1. **Given** the committed reference files and coverage record, **When** `studio stats validate` runs, **Then** every
   id is `validated`, `cases` equals the reference file's case count, and cluster_bootstrap_ci carries `min_clusters`
   12 and the coverage record path, as stats.py.
2. **Given** a reference directory where fisher_exact's first expected p is moved by 1e-4, **When** the command runs
   with `--reference-dir`, **Then** fisher_exact is `failed` and its first failure text equals stats.py's for the same
   directory.
3. **Given** a reference directory without a file for an id, **Then** that id is `failed` with "reference file
   unreadable: FileNotFoundError", as stats.py.

### User Story 2 - Re-run the cluster-bootstrap coverage simulation (Priority: P1)

The validated minimum cluster count (12) comes from a seeded simulation (2 statistics x 2 ICCs x 4 cluster counts, 1,000
replications, 999 resamples, beta-binomial and normal clusters, plus a case-level Wilson check). `--simulate` re-runs it
in C++ and must give the committed record tests/r6/stats/cluster_bootstrap_coverage.json byte for byte.

**Why this priority**: the cluster method's validation rests on this record; re-binding cluster_bootstrap_ci to C++
needs the C++ simulation to reproduce it.

**Independent Test**: `studio stats validate --simulate --record-out FILE` writes a record whose bytes equal the
committed one.

**Acceptance Scenarios**:

1. **Given** `--simulate`, **When** the command finishes, **Then** the record (cells with hits strings, coverage and
   Monte Carlo SE, min_clusters, wilson_d4) equals the committed record exactly, and the document uses it.
2. **Given** no `--simulate`, **Then** the committed record (or `--record FILE`) is read, as stats.py.

### User Story 3 - Re-bind every id to its C++ function with a deviation entry, with no window (Priority: P1)

validated_methods.json switches from stats.py functions to the C++ functions in one commit: every id's binding names the
C++ function and the `studio stats` command that exposes it, and a deviation entry {id, date, reason, old, new} records
each switch. The file is generated by `studio stats validate --out`, never by hand, and the runner's method gate
behaves the same before and after.

**Why this priority**: risk R3: a bound id must never be without a validated function.

**Independent Test**: governance.r7_stats_binding: the committed file equals a fresh `studio stats validate` output byte
for byte; every id is validated and bound to a C++ function; there is one deviation entry per id; the oracle (stats.py
`validated_methods`) gives the same status, cases and failures per id. `governance.r6_runner_refuses_unvalidated_method`
passes on the commit before and the commit after the switch.

**Acceptance Scenarios**:

1. **Given** the re-bound file, **Then** each of the 20 ids has `function` = the C++ function name, `command` = its
   `studio stats` command, `oracle` = the stats.py function, `status` validated, and the top-level `deviations` list has
   exactly one entry per id with old = "stats.py:<function>" and new = the C++ function.
2. **Given** the runner with the re-bound file, **When** an entry names an unlisted method (bca_ci), **Then** it is
   refused before analysis as before.
3. **Given** a hand edit of the file, **Then** governance.r7_stats_binding fails.

### User Story 4 - Coverage of the parity oracle is reported (Priority: P2)

`governance.r6_stats_parity` reports which stats.py methods it compares with C++ and fails if a validated id, or a
power or multiverse function ported in MG-903/MG-904, has no parity case.

**Acceptance Scenarios**:

1. **Given** the parity test, **Then** it prints "covered 20/20 validated ids" and the list of ported non-id functions,
   and fails on a planted removal of one id's cases.

### Edge Cases

- A reference file whose `function` differs from the binding's stats.py function: "<id>: not a validated id or wrong
  function '<f>'" as stats.py.
- A case that throws in C++ (stats.py would raise): failure "<case>: <PythonType>: <message>" (see Clarifications).
- Zero cases and no failures: "no reference cases".
- No coverage record: cluster_bootstrap_ci failed with "no simulated cluster count reaches coverage 0.93".
- The simulation's workers: at most 4 threads (SIM_WORKERS); results do not depend on the thread count.
- The Wilson note formats coverage to 3 decimals as stats.py (`f"{x:.3f}"`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio stats validate` MUST accept `--reference-dir DIR` (default tests/r6/stats/reference), `--record
  FILE` (default tests/r6/stats/cluster_bootstrap_coverage.json), `--simulate`, `--record-out FILE` (with
  `--simulate`: where the record is written, indent 1, sort_keys, LF, as stats.py) and `--out FILE` (where the document
  is written, indent 2, sort_keys, LF); paths relative to the working directory.
- **FR-002**: For every id in stats.py VALIDATED_METHODS order the command MUST run the reference cases through the
  C++ function exactly as REFERENCE_CALLS does (same arguments, defaults and output fields), with `_close` and the
  exact-distribution mass check of stats.py, and report status, cases and failures as `validated_methods` does.
- **FR-003**: `--simulate` MUST port sim_replication exactly (random.Random(seed) with seed = 20261203 + 100003 x cell +
  replication; betavariate and gauss as CPython 3.12; the cluster bootstrap at that seed with 999 resamples; the
  case-level Wilson) and write the record equal to stats.py's `run_simulation()` output.
- **FR-004**: The document MUST keep the stats.py shape (schema mg.stats.validated_methods/1, methods with cases,
  failures, reference, status, min_clusters and coverage_record for cluster_bootstrap_ci, notes) and add per id
  `function` (C++ function), `command` (studio stats command), `oracle` (stats.py function), a top-level `deviations`
  list (one {id, date 2026-12-07, reason, old, new} per id, in id order), `notes.ported` ({stats.py function: proving
  test} for the power and multiverse functions of MG-903/MG-904, which are not method ids) and `generated_by` naming
  `studio stats validate`.
- **FR-005**: The committed scripts/experiments/validated_methods.json MUST be switched to that document in one commit
  covering all 20 ids, and only after core.r7_stats_validate shows every id validated in C++; the commit before keeps the
  stats.py document.
- **FR-006**: governance.r7_stats_binding MUST check: file bytes equal a fresh command output; every id validated and
  bound to a C++ function and a command; exactly one deviation per id; the stats.py oracle's `validated_methods` gives
  the same status, cases and failures for every id; the ids equal VALIDATED_METHODS.
- **FR-007**: governance.r6_stats_parity MUST report coverage of every validated id and every ported power and
  multiverse function, and fail when one is not covered.
- **FR-008**: The runner's method gate, the cluster-count gate and `governance.r6_runner_refuses_unvalidated_method`
  MUST behave identically with the re-bound file (they read status and min_clusters only).
- **FR-009**: tests/r6/stats/test_validation.py MUST keep its checks against the stats.py oracle, comparing status,
  cases, failures and min_clusters with the file instead of the whole bytes (the bytes are checked by
  governance.r7_stats_binding).
- **FR-010**: Refusals exit 2 (`studio.usage.params` for unknown options or `--record-out` without `--simulate`,
  `studio.usage.data` for an unwritable output); an id that fails validation is reported in the document with exit 0
  (as stats.py), never hidden.
- **FR-011**: The command MUST be in the studio catalog for both hosts (closed params schema, result schema, side
  effect write, limited to the files named by `--out` and `--record-out` (nothing is written without them), no song, exit codes 0/1/2, executed examples), with
  catalog docs, action audit and generated client regenerated; every result key appears in a real capture.
- **FR-012**: stats.py stays unchanged as the parity oracle; code Qt-free and network-free; output canonical JSON with
  no clock, host or absolute path (the document names only the repository-relative paths stats.py writes; the
  result's `written` lists file names without directories).
- **FR-013**: Evidence: the ctest logs of the tests named in SC-005 in the gate run; the equivalence log
  `specs/905-mg-905-studio-stats-validate-and-rebind/equivalence-log.md` with the per-id binding table, the
  simulation byte comparison, and the `governance.r6_runner_refuses_unvalidated_method` result on the commit before
  and the commit after the switch (with both shas).

### Key Entities

- **Validated-methods document** (mg.stats.validated_methods/1): methods {id: {status, function, command, oracle,
  reference, cases, failures[, min_clusters, coverage_record]}}, deviations [{id, date, reason, old, new}], notes,
  generated_by.
- **Coverage record** (mg.stats.cluster_bootstrap_coverage/1): as stats.py.
- **Validate result** (schema mg.stats.validate/1): `document`, `simulated` (bool), `record` (when simulated),
  `written` (repository-relative names of the files written).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20 of 20 ids validated in C++ with the stats.py case counts.
- **SC-002**: The simulated record is byte-identical to the committed record.
- **SC-003**: The full simulation finishes in under 5 minutes on the development machine with at most 4 threads.
- **SC-004**: 20 deviation entries, one per id; zero commits in which an id is bound to a function without a validated
  status.
- **SC-005**: `ctest -R "^(core\.r7_stats_validate|governance\.r7_stats_binding|governance\.r6_stats_parity|governance\.r6_runner_refuses_unvalidated_method)$"`
  passes.

## Assumptions

- The MG-714 "method ids" are sign_test and permutation_test (the ids MG-714 added); the specification curve and power
  functions are not validated ids, so they are listed in the document's `notes.ported` with their parity tests instead
  of new ids (adding ids would change the registry the frozen entries name).
- `python -I scripts/experiments/stats.py validate` keeps writing the old-format document if run by hand; the binding
  test then fails, which is the intended guard (stats.py is not edited).
- Synthetic, reference and simulated inputs only; no registered evaluation input or holdout is read.
