# Feature Specification: Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test (MG-975)

**Feature Branch**: `feat/mg-931-975-entries-runner`

**Created**: 2026-12-08

**Status**: Draft

**Input**: User description: "MG-975: Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration
test, plus the entry-conversion kit (planted-callable to planted-fixture mapping, residual Python template,
governance.r7_residual_python). Acceptance per round7-plan MG-975: rows O2, O3, O9 with the stand-ins (crash, timeout,
start failure give the same records as today); a recorded file without a same-run manifest is refused; a planted
recorded-input file with a registered input hash fails the no-peek check; the regeneration test fails on a planted stale
fixture; the residual check fails on a planted baseline site in neither place; T1/T2 section 6; inputs D, S, P only;
`ctest -R "^(evidence\.r7_runner_failure_standins|governance\.r7_recorded_inputs_no_peek|governance\.r7_fixture_regeneration|governance\.r7_residual_python)$"`
passes."

## Clarifications

### Session 2026-12-08

- Q: When does `governance.r7_residual_python` treat an entry as converted (and so require all its baseline sites)? → A:
  When tests/r6/eNN/residual_eNN.py or an assertion map specs/*/evidence/test_eNN.assertion-map.md exists; until then the
  entry is pending (counted, never failed). Lead decision, reversible.
- Q: May a committed file equal a recorded source of a past run? → A: Only through a reviewed allow-list row whose
  `equals` names the corpus-census path registering the same sha256 (a committed record of that run, e.g. the MG-642
  record fixture); sealed matches are never allowed. Four rows were reviewed at introduction (the MG-642 record and three
  byte copies of the R6-004 development songs main-01/02). Lead decision, reversible.
- Q: Which capture folders does the regeneration test rebuild? → A: Those whose output is a plain studio command on a
  development input (E43's validity_levels.json today, with volatile source commit and revision); the others (e02, e31,
  e52, e57, e59, e63, m3, m6) are listed as not_regenerated with the reason (multi-step realisation, recorded MCP
  sessions or seeded runs the runner drives). Lead decision, reversible.
- Q: How does the test pick a failure mode, and which modes run on which platform? → A: The stand-in reads one
  environment value (crash, hang, startfail) that the test sets for the runner; crash and timeout run everywhere, the
  0xC0000142 start failure only on Windows.
- Q: What are the hash floors of the no-peek lists? → A: The list sizes at the branch base (72 sealed, 74 manifest, 22
  recorded-source); a list below its floor fails closed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failing studio leaves the same records as today (Priority: P1)

An engineer changes the experiment runner. A test makes the studio crash, hang past its timeout and fail to start, and
checks that the runner still writes the records it writes today for each failure: the attempt line, the recorded-input
listing line with an empty recorded file, and a result in which the analysis saw the failure, never a silent success.

**Why this priority**: Runs of record depend on technical failures being recorded the same way, so that every
exclusion is traceable (rows O2, O3 and O9 of the equivalence checklist).

**Independent Test**: `ctest -R "^evidence\.r7_runner_failure_standins$"` passes; it fails when the runner records a
failure differently.

**Acceptance Scenarios**:

1. **Given** a planted experiment whose one studio call reaches a crashing stand-in, **When** the runner runs it in dry
   mode, **Then** the attempt line and the listing line carry the crash exit code, the recorded file is empty, and the
   result reports the exit and no envelope.
2. **Given** a stand-in that hangs, **When** the call's 5 s timeout passes, **Then** the records say `timeout` in the
   same places.
3. **Given** a stand-in that exits with the start-failure code (0xC0000142, Windows only), **Then** the records carry
   that code; on other platforms this mode is not planted.

### User Story 2 - No committed file carries the bytes of a registered input (Priority: P1)

Before the candidate SHA, an engineer runs one check proving that no tracked file (and no file under extra test roots)
is a byte copy of a sealed holdout input, of a recorded source of a past run, or of a development fixture outside its
registered place, unless a reviewed allow-list row says why. The analysis also refuses a recorded file that has no
manifest of the same run.

**Why this priority**: Peeking at registered inputs would void the preregistration of every experiment of record.

**Independent Test**: `ctest -R "^governance\.r7_recorded_inputs_no_peek$"` passes on the repository; its self-tests
plant each violation and each must be caught.

**Acceptance Scenarios**:

1. **Given** a planted committed file with a sealed hash, **Then** the check fails, whatever the allow-list says.
2. **Given** a planted copy of a recorded source or of a development fixture with no allow-list row, **Then** it fails;
   with a row naming the registered place of the same bytes, it passes.
3. **Given** a missing allow-list or a list source below its hash floor, **Then** the check fails closed.
4. **Given** a run folder without `steps.json`, or a listing whose lines name another run, **When** the analysis command
   reads it, **Then** it refuses with exit 7 and `entry.refused.recorded.missing` or `entry.refused.recorded.other_run`.

### User Story 3 - Real-output fixtures are proven current (Priority: P2)

An engineer runs a check that rebuilds every non-planted fixture (real studio outputs on development inputs, pinned by
sha256) from the current build and compares it with the committed copy.

**Why this priority**: A stale fixture would make a converted entry test pass against outputs the product no longer
produces.

**Independent Test**: `ctest -R "^governance\.r7_fixture_regeneration$"` passes; a planted stale copy and a planted stale
pin each fail.

**Acceptance Scenarios**:

1. **Given** a capture folder with a regenerate row, **When** the check runs, **Then** the committed file matches its
   pin and the regenerated output equals it after blanking the declared volatile keys.
2. **Given** a capture folder not listed in the registry, or listed without a reason for not regenerating it, **Then**
   the check fails.

### User Story 4 - Entry conversions have a kit and a residual-Python guard (Priority: P2)

An engineer converting an in-process entry test uses the kit: a mapping from each old planted callable to the planted
recorded fixture that replaces it, a residual Python template, and a check that every baseline site of the residual
baseline is either kept in the entry's residual file or marked unneeded in its assertion map.

**Why this priority**: The 41 entry conversions (HD, HE) depend on it; a dropped residual assertion would weaken a test
silently.

**Independent Test**: `ctest -R "^governance\.r7_residual_python$"` passes; a planted baseline site in neither place
fails.

**Acceptance Scenarios**:

1. **Given** a converted entry whose baseline site appears in neither its residual file nor its assertion map, **Then**
   the check fails naming the site.
2. **Given** an entry not yet converted, **Then** it is counted as pending and does not fail.

### Edge Cases

- A stand-in that hangs is stopped by the call's own timeout; the test's CTest timeout (600 s) is a backstop only.
- A scan root outside tests/ or specs/ is refused; the CTest check never walks out/.
- Certificate mode (candidate SHA only, never run by CTest) refuses any path resolving under the holdout folder or its
  backup, links included, and prints paths and hashes only. The operator passes both folders with `--forbid`; without
  it the mode refuses to run, and no test source names those folders (`governance.r7_tests_no_holdout_names`).
- A capture folder whose outputs depend on time or commit lists those keys as volatile; no other byte may differ.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `evidence.r7_runner_failure_standins` MUST run the retained runner (as a subprocess) on a planted root
  whose studio CLI is a test-only stand-in, for the modes crash, timeout and (Windows) start failure, and MUST check the
  attempt line, the listing line, the empty recorded file and the result against hand-written expected values.
- **FR-002**: `governance.r7_recorded_inputs_no_peek` MUST read the registered hashes only from the list files (sealed
  list, fixture manifest without schema files, corpus census, frozen entries), fail closed on a missing or short list
  (floors 72, 74, 22), and hash every tracked file plus each extra scan root under tests/ or specs/.
- **FR-003**: A sealed match MUST always fail; a fixture-manifest match MUST pass only at its registered path or through
  an allow-list row whose `equals` is a registered manifest path; a recorded-source match MUST pass only through an
  allow-list row whose `equals` is the census path registering the same sha256. Each row names path, entry, reason and
  equals.
- **FR-004**: The analysis command MUST refuse a recorded file without a same-run `steps.json` (exit 7,
  `entry.refused.recorded.missing`) and a listing of another run (exit 7, `entry.refused.recorded.other_run`); the
  no-peek test checks both on planted folders.
- **FR-005**: `governance.r7_fixture_regeneration` MUST list every capture folder `tests/evidence/entries/*/real` in its
  registry, regenerate each `regenerate` row with the current build and compare after blanking declared volatile keys,
  require a reason for each `not_regenerated` row, and catch a planted stale copy and a planted stale pin.
- **FR-006**: `governance.r7_residual_python` MUST read docs/lab/round7/residual-python-baseline.md and, for each
  converted entry (a residual file or an assertion map exists), find every baseline site either in tests/r6/eNN/residual_eNN.py or marked unneeded in the entry's
  assertion map; a site in neither fails; unconverted entries are reported as pending.
- **FR-007**: The kit MUST provide the residual template (tests/r6/r7/residual_template.py) and the planted-callable to
  planted-fixture mapping (malformed output, wrong hash, missing fields, wrong count, other run, no manifest) with each
  expected outcome named by its refusal or validation code.
- **FR-008**: Each new test MUST declare its include and link allow-lists where it is a C++ program
  (`governance.r7_test_oracle_allowlist`), use only hand-written constants, sha256-pinned fixtures or test-only
  hashing as expected values (T1), and use inputs D, S and P only, never registered mode, out/r6-holdout or its backup.
- **FR-009**: No test opens a network connection or spends anything; the only provider is the mock.

### Key Entities

- **Stand-in**: a test-only program that behaves as the studio CLI in one failure mode chosen by an environment value.
- **Allow-list row**: path, entry, reason, equals; reviewed in its own commit.
- **Regeneration registry**: per capture folder, regenerate rows (file, program, arguments, volatile keys) or a
  not_regenerated reason.
- **Residual baseline site**: an entry, an old line and an attribute or function name.

## Success Criteria *(mandatory)*

- **SC-001**: The four named tests pass on the slot build (4 of 4).
- **SC-002**: Every planted violation in the self-tests is caught (0 missed); every planted clean case passes.
- **SC-003**: The repository scan reports 0 unreviewed copies of registered inputs.
- **SC-004**: Every capture folder is listed in the regeneration registry (0 unlisted), and every regenerated output
  equals its committed copy.

## Assumptions

- The runner (scripts/experiments/run_experiment.py) stays Python and is reached only as a subprocess (lead rule T4).
- Rows O2, O3 and O9 are covered for the studio-failure path of the runner; the journal, preflight and wrapper parts
  were accepted by their own features (MG-950/952, MG-915/951, MG-961/963/964).
- No old Python harness exists for these four tests, so no assertion map or mutation run of an old file applies; T2
  applies to their registration (names, labels, timeouts, pass lines).
- Today's records of a failed studio call are the ones the runner writes now: exit code or `timeout`, `ok`,
  `error_code` and `envelope_sha256` null, and an empty recorded file listed with the sha256 of empty output.
