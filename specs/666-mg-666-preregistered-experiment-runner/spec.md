# Feature Specification: Preregistered experiment runner

**Feature Branch**: `feat/mg-666-experiment-runner`

**Created**: 2026-12-04

**Status**: Draft

**Input**: MG-666 (R6-002), theme T1 (Experiment harness and evidence flow), Round 6 bootstrap and experiment harness;
kind build; cost offline. Informs paper reason C20-R3 (inventory.md); moves no claim reason.

## Why

Every Round 6 experiment is preregistered as a frozen entry `Exx` in `docs/lab/round6/experiments-r6.md`, identified by
its entry sha256. The evidence pack of Paper v2 is only credible when each run is reproducible from its manifest and
cannot silently change its analysis after the data are seen (Nosek et al. 2018, doi:10.1073/pnas.1708274114,
preregistration; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285, record every intermediate result). One runner
for every entry enforces the freeze, records what was run on which build, and reports every outcome, including null,
not estimable and refused runs, in one fixed shape.

**Who**: experiment features and agents scripting the studio CLI (they run entries through the runner), and the lead
verifying evidence before recording a feature.

## Clarifications

### Session 2026-12-04

- Q: Python or C++? → A: Python with `python -I`, invoking the shipped binaries; it adds no dependency beyond the standard library.
- Q: Where do results go? → A: docs/lab/engineering/rounds/round6/results/E-NN/ (result.md, manifest.json, attempts.jsonl, deviations.md) plus .autonomy/evidence/<MG>/.
- Q: Which statistics implementation is the reference? → A: The shipped C++ include/midigenesis/analysis/paired_stats.h is the reference for semantics: Wilcoxon signed-rank drops zero differences, uses mid-ranks and the exact conditional null distribution of the doubled ranks up to kExactLimit (300) non-zero pairs and the tie- and continuity-corrected normal approximation above; Holm (used once, by R6-090, not by the runner) is step-down with ties ordered by input position; percentile intervals use quantile7 (Hyndman-Fan type 7); the rank-biserial bootstrap counts resamples without a non-zero difference as r = 0. The Python code starts from a copy of docs/lab/paper/exp/stats.py (wilson, mcnemar_exact, holm, spearman, kendall_tau_b, bootstrap_ci; copied, never imported from docs/lab) and is aligned to paired_stats.h where they differ (stats.py's bootstrap_ci takes index percentiles, not quantile7); every difference is listed in scripts/r6/stats/README.md.
- Q: Imports under `python -I`? → A: `-I` removes the script directory from sys.path, so every entry script inserts its own directory explicitly (`sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))`) before `import stats`, as the existing scripts do; a governance test runs the runner with `python -I` from another working directory.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A frozen entry cannot be changed silently (Priority: P1)

An experiment feature runs `python -I scripts/r6/run_experiment.py Exx`. The runner reads the entry verbatim,
recomputes its sha256 and compares it with the registered hash; any difference refuses the run before any data are
touched.

**Why this priority**: without the freeze check a preregistration means nothing; every other story builds on it.

**Independent Test**: `governance.r6_runner_refuses_changed_hash` plants an entry whose text differs by one character
from its registered hash and checks the refusal, and an unknown entry id.

**Acceptance Scenarios**:

1. **Given** an entry whose text hashes to its registered sha256, **When** the runner is started for it, **Then** the
   run proceeds and the manifest records the entry sha256.
2. **Given** an entry whose text was changed after registration (one character differs), **When** the runner is
   started, **Then** it writes no result data, prints `not_run: freeze_mismatch` naming the entry, the registered and the
   computed hash, writes result.json with `outcome: not_run` and reason `freeze_mismatch`, and exits 7 (refused, R6-061
   table).
3. **Given** an entry id that is not in the registry, **When** the runner is started, **Then** it exits 2 (usage) with
   one diagnostic line and writes nothing.

---

### User Story 2 - Every run is reproducible from its manifest (Priority: P1)

Every run, dry or registered, writes a manifest with everything needed to repeat it and an attempt log with every
studio CLI call, exit code and exclusion, a deviation log, and a result file in one fixed shape.

**Why this priority**: the evidence pack (R6-090) reuses a result only when its manifest matches the reuse key.

**Independent Test**: `governance.r6_runner` runs a planted entry on its dry path and checks every manifest field, the
attempt log, the deviation log and the result schema; it also runs the runner with `python -I` from another working
directory.

**Acceptance Scenarios**:

1. **Given** a planted entry and a built studio CLI, **When** the runner completes a dry run, **Then** manifest.json
   holds: entry id and sha256, evidence source commit, preset, compiler full version and flags (/fp mode), build type,
   Qt flag, engine version, seeds, fixture-set sha256 and fixture-manifest sha256, start and end UTC, the commit of the
   driving tree and whether it was clean, the sha256 of scripts/r6/**, the runner version, the entry's weight, family,
   moves, methods, fallback and support predicate, the run mode (registered or dry) and binary sha256 marked
   informational.
2. **Given** a run that calls the studio CLI, **When** it ends, **Then** attempts.jsonl has one line per call with the
   program, arguments, exit code, envelope `ok` and error code, and one line per exclusion with its reason.
3. **Given** any run, **When** it ends, **Then** deviations.md exists (stating "none" when there is none) and
   result.json plus result.md hold the outcome word.
4. **Given** the runner is started with `python -I` from a working directory outside the repository, **When** it runs a
   planted entry, **Then** it imports its statistics package and completes as from the repository root.
5. **Given** a tree without the fixture manifest, **When** a dry run completes, **Then** the manifest records the
   fixture hashes as null and a check entry names the missing manifest; **When** a registered run starts on that tree,
   **Then** it is refused as `not_run: fixture_mismatch`.

---

### User Story 3 - Null, not estimable and refused runs are reported truthfully (Priority: P1)

The result names one outcome from `support | null | contrary | not_estimable | not_run`. A null outcome states the
minimum detectable effect; not_estimable and not_run carry a reason and are never worded as null or as
"not distinguished".

**Why this priority**: the paper reports null and contrary results like supporting ones; a missing MDE or a mislabelled
outcome is the failure this feature must detect.

**Independent Test**: `governance.r6_runner_null_report` runs a planted null entry, a planted no-data entry and a planted
analysis that returns a result without MDE.

**Acceptance Scenarios**:

1. **Given** a planted inferential entry whose data show no effect, **When** the runner runs it, **Then** result.json
   has `outcome: null`, the estimate, its interval, the raw p and the MDE at the achieved n, and result.md states the
   MDE.
2. **Given** a planted entry whose primary data do not exist (a declared data gate not met), **When** the runner runs
   it, **Then** the outcome is `not_estimable` with its reason and coverage table, and result.md contains neither the
   word "null" nor "not distinguished".
3. **Given** an analysis that returns a result without outcome, interval (for a sampled primary) or MDE, **When** the
   runner validates it, **Then** the run is reported as failed (exit 5, validation) with the missing field named and no
   result file claims an outcome.

---

### User Story 4 - Only validated statistical methods run (Priority: P1)

Before a confirmatory run (weight `contrast`, an inferential primary) the runner checks every method the entry names
against the validated-methods list written by the statistics-library validation feature (R6-127). Censuses skip the
check.

**Why this priority**: an unvalidated method would make a registered p meaningless.

**Independent Test**: `governance.r6_runner_method_gate`.

**Acceptance Scenarios**:

1. **Given** a planted contrast entry naming a method absent from validated_methods.json, **When** the runner runs it,
   **Then** the outcome is `not_run: method_not_validated` naming the method, and no analysis runs.
2. **Given** the same entry with a method marked failed, **When** the runner runs it, **Then** the same refusal names
   that method.
3. **Given** the refusal and an explicit request to use the entry's pre-named fallback, **When** the fallback is
   validated (or `descriptive`), **Then** the analysis runs with the fallback and deviations.md logs the refused method
   and the fallback used.
4. **Given** a census entry naming no methods, **When** the runner runs it, **Then** the method check is skipped and
   recorded as skipped in the manifest.

---

### User Story 5 - Raw p only, never Holm (Priority: P1)

The runner records the raw p of each inferential primary and the raw outcome of the support predicate evaluated on it;
it never computes or records a Holm-adjusted value for the primary (Holm runs once, in the evidence pack R6-090).

**Independent Test**: `governance.r6_runner_raw_p_only`.

**Acceptance Scenarios**:

1. **Given** a planted inferential entry, **When** the runner runs it, **Then** result.json holds `p_raw` for the
   primary and no key naming an adjusted or Holm p in the primary block.
2. **Given** an analysis that returns a Holm-adjusted primary p, **When** the runner validates it, **Then** the result
   is rejected (exit 5) naming the forbidden key.

---

### User Story 6 - Registered runs only on the evidence build (Priority: P1)

A registered run (`--bin-root <tree>`, not dry) checks the `--version --json` of every CLI it calls in each named
configuration the entry uses (release, core-release, fp-fast-probe) against the R6-230 record
docs/lab/engineering/rounds/round6/evidence-build.json: source commit, build type, /fp mode, Qt flag and compiler full
version must all equal it (never matched on binary sha256).

**Independent Test**: `governance.r6_runner_wrong_build` and `governance.r6_runner_bin_root`.

**Acceptance Scenarios**:

1. **Given** binaries whose `--version --json` reports another source commit than the record, **When** a registered run
   starts, **Then** it is refused as `not_run: wrong_build` naming the CLI and the differing field.
2. **Given** a `--bin-root` tree whose `midigenesis --version --json` reports another build type, /fp mode, Qt flag or
   compiler version, **When** a registered run starts, **Then** it is refused the same way.
3. **Given** a `--bin-root` tree missing a configuration the entry declares or a CLI the record lists, **When** a
   registered run starts, **Then** it is refused as `not_run: wrong_build` naming what is missing.
4. **Given** a registered run with no evidence-build record, **When** it starts, **Then** it is refused as
   `not_run: wrong_build`.
5. **Given** a matching tree and a driving tree with uncommitted changes, **When** a registered run starts, **Then** it
   is refused as `not_run: dirty_tree` (a dirty run is never of record).
6. **Given** a matching tree, the frozen rules and a clean committed driving tree, **When** a registered run starts,
   **Then** every check passes, the analysis runs and the manifest records mode `registered`, the evidence source commit
   and each CLI's `--version --json`.

---

### User Story 7 - Frozen claim-table rules (Priority: P2)

This feature freezes docs/lab/engineering/rounds/round6/claim-table-rules.md (how support thresholds and claim-reason
statuses aggregate entries, and the round-level threshold with its multiplicity rule) and records its sha256 in the
runner's frozen file. A registered run is refused while the rules file is missing or its hash differs.

**Independent Test**: `governance.r6_claim_table_rules_frozen`.

**Acceptance Scenarios**:

1. **Given** the committed rules file and frozen file, **When** the check runs, **Then** the recorded sha256 equals
   the file's sha256 and the file states every required rule.
2. **Given** the rules file is missing or one byte differs, **When** a registered run starts, **Then** it is refused as
   `not_run: rules_not_frozen`.

---

### User Story 8 - Python statistics equal the shipped C++ reference (Priority: P2)

The Python statistics package gives the same values as `paired_stats.h` on shared parity fixtures, and the C++ reference
reproduces published worked examples.

**Independent Test**: `core.r6_stats_parity_reference` (C++ against published values, Qt-free, every preset) and
`governance.r6_stats_parity` (Python against the C++ output).

**Acceptance Scenarios**:

1. **Given** the shared parity vectors, **When** the C++ parity program writes its results and the Python package
   computes the same quantities, **Then** Wilcoxon W+, W-, n, zeros, two-sided p, rank-biserial r, Holm-adjusted p,
   quantile7 values and the seeded bootstrap interval agree within 1e-12 (bootstrap exactly).
2. **Given** the published worked examples in the parity fixture, **When** the C++ parity program checks them, **Then**
   every value matches its published reference within the stated tolerance and the program prints its OK line.
3. **Given** a planted Python difference (one value perturbed), **When** the parity comparison runs, **Then** it fails
   naming the quantity.

### Edge Cases

- Entry text with trailing newlines or the last entry of the file: the hash uses the text up to the next `## ` line
  with trailing newlines removed.
- Unknown run options, missing entry id: exit 2, nothing written.
- A studio CLI call that times out or crashes is an exclusion only when the entry's exclusion rules declare technical
  failures; it is logged in attempts.jsonl either way.
- A registered result directory that already holds a recorded result: the runner refuses to overwrite it (exit 7); a
  recorded outcome is never re-run to change it.
- Validated-methods list absent: every method counts as not validated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runner MUST read entry `Exx` verbatim from docs/lab/round6/experiments-r6.md, compute its sha256 per
  the file's freeze rule and refuse (`not_run: freeze_mismatch`) unless it equals both the Index hash and the hash in
  the runner's frozen file.
- **FR-002**: The runner MUST parse the entry fields it records (weight, family, moves, methods, fallback, support
  predicate, build configuration per arm) and copy them unchanged into the manifest.
- **FR-003**: The runner MUST write manifest.json, attempts.jsonl, deviations.md, result.json and result.md for every
  run that passes argument parsing, including refused runs (outcome `not_run` with reason code); the only exception is
  the refused overwrite of a recorded registered result, which writes nothing (Edge Cases).
- **FR-004**: The manifest MUST hold every field of US2 scenario 1, including the reuse key fields (entry sha256,
  evidence source commit, preset, compiler full version, seeds, fixture-set sha256, driving commit, scripts/r6 sha256,
  runner version); binary sha256 MUST be marked informational and never used in a check.
- **FR-005**: The result MUST carry `outcome` in {support, null, contrary, not_estimable, not_run}; support, null and
  contrary MUST carry the estimate and the MDE at the achieved n (a number for contrast entries; for census, check,
  by_construction and reanalysis entries a number or an explicit `not_applicable` statement with its reason), and for
  contrast entries (the entries that sample units and have an inferential primary) the interval and the raw p;
  not_estimable MUST carry a reason and a coverage table; not_run MUST carry a reason code.
- **FR-006**: result.md MUST render not_estimable and not_run without the words "null" and "not distinguished".
- **FR-007**: Before a confirmatory (contrast) run the runner MUST check each method against
  scripts/r6/stats/validated_methods.json and refuse (`not_run: method_not_validated`, method named) any absent or failed
  method; the fallback is used only on explicit request and logged as a deviation; census-type entries skip the check.
  The gate applies in dry and registered runs alike, so a dry run shows the refusal a registered run would get.
- **FR-008**: The runner MUST NOT compute Holm and MUST reject an analysis result whose primary carries an adjusted p.
- **FR-009**: A registered run MUST check every CLI the evidence-build record lists for each configuration the entry
  uses, through `--version --json`, and refuse (`not_run: wrong_build`) any difference in source commit, build type, /fp
  mode, Qt flag or compiler version, a missing CLI or configuration, or a missing record.
- **FR-010**: A registered run MUST be refused while claim-table-rules.md is missing or its sha256 differs from the
  frozen file (`not_run: rules_not_frozen`), and while the driving tree is dirty (`not_run: dirty_tree`).
- **FR-011**: Apart from the `--version --json` build checks of FR-009, the runner MUST call product behaviour only
  through the studio CLI (`midigenesis_ws studio` or
  `midigenesis_studio_core studio`) with `--json`, and log each call in attempts.jsonl.
- **FR-012**: The runner MUST use only the R6-061 exit codes: 0 analysis ran (outcome support, null, contrary or
  not_estimable), 2 usage, 3 io, 5 validation of an analysis result, 7 refused (every not_run outcome, and an overwrite of
  a recorded result); no new code; the verdict is always in result.outcome.
- **FR-013**: The statistics package MUST provide Wilson, percentile bootstrap (10,000 resamples, seed 20261203,
  quantile7 percentiles), Holm, Wilcoxon signed-rank (paired_stats.h semantics, one- and two-sided), exact McNemar and
  Spearman with bootstrap CI, using only the standard library, with differences to the paper's stats.py listed in its
  README.
- **FR-014**: The parity program MUST link mg_core only (Qt-free, built in every preset) and the Python package MUST
  equal its output on the shared fixtures.
- **FR-015**: claim-table-rules.md MUST state: the support threshold per entry is its `support_rule`, evaluated on
  the Holm-adjusted p (R6-090); per reason, `newly backed` needs at least one contrast entry with that family whose rule
  holds on the Holm-adjusted p and no contrast entry of that family whose outcome is contrary; any contrary outcome
  gives `measured: contrary`; only null outcomes give `measured: null`; census, check, by_construction and reanalysis
  entries never change a status; Holm's m is the preregistered number of members, a member that ended not_run or
  not_estimable counts with p = 1 and is named; the round-level threshold (at least six reasons newly backed) uses
  Holm across all registered primaries (m = the number of registered primaries with a claim family) while the
  per-reason families stay as they are.
- **FR-016**: The runner MUST work offline with zero outbound connections, contact no provider, read no credentials
  and write no home-directory path into any output.
- **FR-017**: Registered results MUST go to docs/lab/engineering/rounds/round6/results/E-NN/; dry runs MUST go to an
  output folder outside that tree and be marked dry, never of record; a copy of the run files goes to the feature's
  evidence folder (`.autonomy/evidence/<MG>/`, Clarification Q2) given on the command line.
- **FR-018**: The runner MUST also refuse, with outcome `not_run` and exit 7, an entry without its analysis
  (`analysis_missing`), a registered run whose fixture manifest is missing or whose fixture-set hash differs from the
  evidence-build record (`fixture_mismatch`), and record `not_run: invalid_result` (exit 5) when the analysis result
  fails validation.
- **FR-019**: The feature MUST leave the runner self-test evidence `.autonomy/evidence/MG-666/runner-selftest.json`
  (command, exit code, log sha256, revision of each named test run).

### Key Entities

- **Entry**: a frozen preregistration `Exx` with its registered sha256 and fields.
- **Run manifest**: the reproduction record and reuse key of one run.
- **Attempt log**: one JSON line per studio CLI call or exclusion.
- **Result**: outcome, primary block (metric, estimate, interval, raw p, MDE, n) and secondaries.
- **Evidence-build record**: R6-230's per-configuration provenance used by the wrong-build check
  (docs/lab/engineering/rounds/round6/evidence-build.json; schema in contracts/evidence-build.md).
- **Validated-methods list**: R6-127's method ids with status (scripts/r6/stats/validated_methods.json; schema in
  contracts/validated-methods.md).
- **Frozen file**: the runner's record of registered entry hashes and the claim-table-rules sha256
  (scripts/r6/runner/frozen.json; schema in contracts/frozen-file.md).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted modified entries are refused before any analysis (0 accepted).
- **SC-002**: 100% of results of the planted runs carry an outcome, and every support/null/contrary result carries
  estimate, interval (sampled) and MDE; a planted result missing any of them is rejected.
- **SC-003**: Every manifest of the planted runs carries all FR-004 fields (0 missing).
- **SC-004**: All planted wrong-build cases (other commit, build type, /fp mode, Qt flag, compiler, missing CLI or
  record) are refused as `not_run: wrong_build`; 0 accepted.
- **SC-005**: Python and C++ statistics agree on 100% of shared parity values; the C++ reference matches 100% of the
  published worked examples.
- **SC-006**: The 10 named tests pass: governance.r6_runner, governance.r6_runner_method_gate,
  governance.r6_runner_raw_p_only, governance.r6_runner_wrong_build, governance.r6_runner_bin_root,
  governance.r6_claim_table_rules_frozen, governance.r6_runner_refuses_changed_hash, governance.r6_runner_null_report,
  governance.r6_stats_parity, core.r6_stats_parity_reference.

## Assumptions

- R6-003 (`--version --json` on midigenesis, midigenesis_ws, midigenesis_ws_mcp) and R6-061 (studio CLI and
  midigenesis_studio_core) are on main; R6-127 (validated_methods.json) and R6-230 (evidence-build.json) are later
  features, so until they land every confirmatory run is refused and every registered run is refused as wrong_build,
  which is the intended safe default.
- The fixture-set hash comes from tests/fixtures/r6/manifest.json (R6-004 contract).
- Recorded LLM data are read only through the R6-220 corpus loader by the analyses of later features; the runner itself
  reads no recorded data.
- Mock and dry runs before the freeze are allowed and never of record.
- Out of scope: Debug builds, paid or live-local provider calls, edits to docs/lab/paper/, ledger and evidence-index
  writes, pushes and releases.
