# Feature Specification: Convert the runner and process harnesses (MG-972)

**Feature Branch**: `feat/mg-931-975-entries-runner`

**Created**: 2026-12-08

**Status**: Draft

**Input**: User description: "MG-972: Convert the runner and process harnesses. Scope: tests/r6/runner (all but
test_stats_parity.py) and tests/r6/process/test_test_lists_per_area.py, converted to C++ test programs or cmake -P
scripts per lead rule T4. Acceptance: converted tests keep names and verdicts; governance.r6_runner_refuses_unvalidated_method
keeps its verdict on the same planted cases; equivalence-checklist section 6 T1 and T2; inputs D, S, P only;
`ctest -R "^(governance\.r6_runner_.*|governance\.r6_test_lists_per_area)$"` passes."

## Clarifications

### Session 2026-12-08

- Q: Which runner harnesses convert under lead rule T4, and which stay Python? → A: A harness converts when it reaches
  retained Python only as a subprocess (argv in, files and exit code out). The eight MG-666 runner tests
  (`governance.r6_runner`, `_runner_method_gate`, `_runner_raw_p_only`, `_runner_wrong_build`, `_runner_bin_root`,
  `_claim_table_rules_frozen`, `_runner_refuses_changed_hash`, `_runner_null_report`) convert: their in-process uses of
  freeze.py (entry hashes, rules hash, `check`, `write`) are replaced by the test-only sha256 and by `freeze.py --check`
  / `--write` run as subprocesses. `governance.r6_test_lists_per_area` converts (it reads files and runs `ctest -N`).
  Three tests stay Python because they import retained Python in-process for what they assert:
  `governance.r6_deviation_planted` and `governance.r6_deviation_report` (tests/r6/runner/test_deviation.py calls
  `run_experiment.deviation_report`, its section markers and the `stats.CALLS` call log in-process) and
  `governance.r6_runner_refuses_unvalidated_method` (test_unvalidated_method.py compares `stats.VALIDATED_METHODS` and
  reads `stats.CLUSTER_BOOTSTRAPS` after in-process calls). Their verdicts stay identical because the files do not
  change. Lead decision, reversible.
- Q: What happens to the shared Python helpers of tests/r6/runner (plant.py, entry_plant.py, entry_sim.py,
  entry_m3.py, tmpclean.py)? → A: They stay: other retained Python tests import them in-process (research.r6_eNN, the
  Round 7 equivalence harnesses, governance.r6_null_wording, the operator wrapper smoke test, the evidence-build tests,
  test_deviation.py and test_unvalidated_method.py). Only the converted test files are deleted. Lead decision.
- Q: Where do planted roots live? → A: In a fresh folder under the system temporary folder, as before (the
  home-directory path check of `governance.r6_runner` keeps its strength because the root sits under the user profile
  on Windows), removed at the end even when files are read-only.
- Q: Is the "same planted cases" rule met when the Python harness is gone? → A: The converted program builds the same
  planted root as tests/r6/runner/plant.py (same fixture files, Index hashes, validated methods, analyses e90-e97 kept
  as Python fixtures, fixture manifest, evidence-build record fields and overrides, git identity and fixed dates) and
  runs the same runner commands in the same order.
- Q: How does the mutation run give old and new the same mutated subject, when the old harness finds the runner
  next to its own file? → A: The mutation runner copies the needed repository parts (scripts/experiments, tests/r6/runner
  with fixtures, the fixture manifest and plan, the rules file, the experiment registry and its frozen and multiplicity
  files) into a scratch tree under the mutation work folder, changes one literal in the copy, and runs the old Python
  file from that copy and the new program with `--repo` set to it. Tracked files are never edited. Lead decision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Runner checks keep guarding the experiment runner without Python harness code (Priority: P1)

An engineer runs the governance suite. The eight runner checks run as one C++ test program with one case per CTest
name, plant the same roots, run the same retained runner commands and print the same pass lines, so every governance
and gate regex is unchanged and a broken runner still fails.

**Why this priority**: These checks guard preregistration, the method gate, raw p, the evidence build and the null
report of every experiment of record.

**Independent Test**: `ctest -R "^governance\.r6_(runner.*|claim_table_rules_frozen)$"` passes on the slot build.

**Acceptance Scenarios**:

1. **Given** the converted program, **When** each of the eight CTests runs, **Then** it prints `r6_<name>: OK` and
   exits 0, as the old harness did.
2. **Given** a mutated copy of the runner or freeze.py (refusal removed, reason changed, file written differently),
   **When** the old and the new harness run against it, **Then** both fail, as the mutation log records.
3. **Given** the CTest property snapshot before and after, **When** compared, **Then** names, labels, timeouts,
   working directories and pass conditions are equal.

### User Story 2 - The test-list layout check runs without Python (Priority: P2)

`governance.r6_test_lists_per_area` checks the tests/ layout and the pre-split name snapshot with a CMake script.

**Why this priority**: It guards that no test name is lost when lists move.

**Independent Test**: `ctest -R "^governance\.r6_test_lists_per_area$"` passes; a planted layout gives exactly the three
expected problems.

**Acceptance Scenarios**:

1. **Given** the repository, **When** the test runs through CTest, **Then** it passes and checks every snapshot name.
2. **Given** a planted top-level add_test, a missing included list or an unincluded per-area list, **When** the layout
   is checked, **Then** each problem is named (old and new fail alike in the mutation run).

### User Story 3 - Retained tests stay exactly as they are (Priority: P3)

`governance.r6_runner_refuses_unvalidated_method` and the two deviation tests keep running the unchanged Python files.

**Independent Test**: those three CTests pass with unchanged files and properties.

### Edge Cases

- A planted root holds read-only git objects: cleanup still removes it.
- The runner times out: the case fails with its exit code, never passes.
- No build directory or other build options: the snapshot case is skipped with its reason and the test still exits 0,
  as the old unittest skip did.
- Windows error mode: the error-mode probe clears this process's error mode first, as the old harness's
  CREATE_DEFAULT_ERROR_MODE child did, so the `json` control still reports a cleared mode.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The eight runner CTests MUST run one converted program case each with the same names, labels
  (`governance`), timeouts (600 s), working directory and pass lines (`r6_<name>: OK`).
- **FR-002**: Each converted case MUST keep every assertion of its old file (one-to-one assertion map per file in
  `evidence/`, never fewer assertions) and the same planted cases.
- **FR-003**: The runner and freeze.py MUST be reached only as subprocesses (`python -I`); expected values MUST come from
  hand-written constants, committed fixtures or the test-only sha256 and JSON reader of tests/harness (T1); the
  registration MUST declare its include and link allow-lists (`governance.r7_test_oracle_allowlist`).
- **FR-004**: `governance.r6_test_lists_per_area` MUST be a cmake -P script with the same name, guard, default
  properties and exit-code pass condition, the same layout rules, the same three planted problems and the same snapshot
  check and skip conditions.
- **FR-005**: Each old harness file MUST be deleted in the same change that adds its replacement, after the mutation
  run recorded both verdicts; the retained helpers and the three retained tests stay unchanged.
- **FR-006**: A mutation run MUST record, per case, old and new verdicts (baselines pass/pass, mutations fail/fail) in
  `evidence/*.mutation-log.txt`, on planted (P) inputs only; no registered mode, never out/r6-holdout or its backup.
- **FR-007**: Pinned fixture files (tests/r6/runner/fixtures, tests/r6/process/test-names-before-split.txt) MUST stay
  byte-unchanged.
- **FR-008**: The converted tests MUST open no network connection and spend nothing: runner calls are dry runs or
  registered runs on planted roots with copies of the built binaries, and no provider other than the mock is ever reached.

### Key Entities

- **Planted root**: a temporary tree laid out like the repository (fixture registry with computed Index hashes, frozen
  file, rules, validated methods, analyses, fixture manifest, optional bin root and evidence-build record, optional git).
- **Assertion map**: per converted file, old line and message to new assertion id and kind.

## Success Criteria *(mandatory)*

- **SC-001**: `ctest -R "^(governance\.r6_runner_.*|governance\.r6_test_lists_per_area)$"` passes (plus
  `governance.r6_runner` and `governance.r6_claim_table_rules_frozen`), 100% of the converted tests.
- **SC-002**: The CTest list diff shows no name removed and no property changed for the converted tests.
- **SC-003**: Every mutation case gives fail/fail and every baseline pass/pass (0 disagreements).
- **SC-004**: Every assertion map has at least as many new ids as old assertions (0 dropped).

## Assumptions

- Python 3 stays available for the retained runner (the tests keep their `Python3_FOUND` guard).
- The fixture analyses e90-e97 stay Python fixtures run by the runner.
- The subject of each converted file: scripts/experiments/run_experiment.py and freeze.py for the eight runner cases;
  the tests/ layout and the CTest list for the test-list check.
