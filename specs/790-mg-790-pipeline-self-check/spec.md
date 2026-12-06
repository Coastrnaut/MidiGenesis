# Feature Specification: Pipeline self-check

**Feature Branch**: `feat/mg-873-790-ledger-b-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-790 (R6-078), theme T16 (Autonomous evidence pipeline), Round 6 autonomous evidence pipeline; kind build;
cost offline. Informs paper reasons C20-R3, C20-R1; moves no claim reason. Builds on MG-786's orchestrator
(`scripts/experiments/evidence.py`), the R6-002 runner's evidence-build check and endpoint poller (E15 method).

## Divergence note

pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Specify..implement ran
and the named tests pass on development fixtures (planted roots, a planted evidence-build record and the slot's Release
binaries, never of record). The run of record (self-check of the frozen-build pipeline run, evidence
`tests/r6/pipeline/selfcheck/planted-report.json` refreshed on the R6-230 evidence build) stays the only open task.

The ledger scope names `scripts/r6/pipeline/selfcheck.py` and `run_all.py`. The owner renamed scripts/r6 to
scripts/experiments on 2026-12-05 and asked for the experiment Python in as few files as reasonable, so the self-check
is a command of the orchestrator, `python -I scripts/experiments/evidence.py selfcheck <run-dir>`, and a step of
`run-all`. The scope's secondary in-process counters of `scripts/offline_probe.py` no longer exist (the script was
retired before this feature); the secondary check is the once-a-second bound-socket sweep the poller already runs
(E15, owner-accepted method), with loopback-only binding (R6-047) checked on every endpoint seen.

## Why

An unattended run is only evidence if it can show it ran the frozen entries on the frozen fixtures with the evidence
build, offline, and that every result it claims is complete. A pipeline that checks itself before and after the run
turns these assumptions into recorded checks (Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285: record every step;
Gundersen and Kjensmo 2018, doi:10.1609/aaai.v32i1.11503: method, data and experiment must be documented for a result
to be reproducible).

**Who**: the lead and agents running the pipeline; the paper's reviewers reading selfcheck.json.

## Definitions

- **Preflight**: checks before any entry runs: `entry_hashes` (every registry entry's sha256 equals the preregistered
  entry text), `fixture_manifest` (the R6-004 fixture manifest exists and its sha256 equals the evidence-build record's
  fixture set, or for a standalone check of an existing run the value that run recorded), `evidence_build` (each studio
  CLI's `--version --json` fields: source commit, build type, compiler, /fp mode, Qt flag, engine version, equal the
  evidence-build record under `--bin-root`; under `--dev-bin` the fields are present and recorded; binary sha256 is
  informational only) and `outbound_probe` (a probe run of the studio CLI makes zero non-loopback connections and binds
  no non-loopback address).
- **Outbound probe**: the poller of the R6-002 runner run out of process on the probe command, sampling the TCP and UDP
  endpoint tables for its process id every 100 ms (no administrator rights) plus a bound-socket sweep once a second and
  at the end. Any endpoint whose remote address is not loopback, or whose local listening or bound address is not
  loopback, fails the check.
- **Postflight**: checks on the finished run folder: `results_complete` (every planned entry has a result with an
  outcome, a primary interval member and an MDE, or a status with a reason), `attempt_logs` (every run entry's attempt
  log parses with consecutive sequence numbers and its exclusion records equal the result's exclusion count),
  `deviations_listed` (every run entry has its deviations file; a resumed run's torn record is in resume.json) and
  `outputs_declared` (no file in the run folder outside the declared outputs: the pipeline's own files and the `E-NN`
  folders of entries that ran).
- **selfcheck.json**: one line per check (`phase`, `check`, `status` pass/fail/skipped, `detail`, `observed` values such
  as hashes), `outcome` `pass` or `selfcheck_failed`. Probe timing (samples, achieved interval, sweeps) goes to
  `selfcheck-probe.json`, an environment file of the bundle (MG-791).

## Clarifications

### Session 2026-12-05

- Q: Command or separate script? → A: `evidence.py selfcheck <run-dir> [--phase pre|post|all]` plus automatic preflight and postflight in `run-all` (owner few-files rule).
- Q: What does run-all do when preflight fails? → A: Nothing runs; the summary outcome is `selfcheck_failed` (exit 0); a stale entry hash alone keeps MG-786's per-entry `entry_hash_mismatch` (FR-005). When postflight fails, the summary outcome becomes `selfcheck_failed` too (the results stay on disk for inspection).
- Q: What is the probe command? → A: The studio CLI `midigenesis_studio_core --version --json` from the binaries in use, under the poller; a hidden test-only option replaces the command so the planted outbound attempt can be shown (the planted child connects to the machine's own non-loopback address, so no packet leaves the host).
- Q: How is a swapped binary detected without comparing binary hashes? → A: By the `--version --json` fields (R6-003): a binary from another build or another program reports different fields or none.
- Q: What counts as "a result with outcome, interval and MDE" for a census entry? → A: The result has an `outcome`; its `primary` block has an `interval` member (two numbers for a contrast entry, null allowed where the runner's validation allows it for census and descriptive entries) and an `mde` (a number or a `not_applicable ...` statement); a `not_run` or `not_estimable` result needs a reason instead.
- Q: Which files are declared outputs of a run folder? → A: plan.json, summary.json, run.log, journal.jsonl, resume.json, selfcheck.json, selfcheck-probe.json, bundle.zip, bundle-manifest.json, and one `E-NN` folder for each entry whose status is `ran` or `failed`; anything else (including a `*.tmp` left after a crash) is a stray output.
- Q: Exit codes? → A: R6-061 classes only: 0 with the verdict in `outcome`; 2 usage; 3 io (run folder missing); 5 validation (malformed registry). A failed check is a verdict, never an exit code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Preflight refuses a run that would not be evidence (Priority: P1)

**Why this priority**: a run on changed entries, changed fixtures, the wrong binaries or with network access must not
start.

**Independent Test**: `governance.r6_selfcheck_preflight` runs preflight on a clean planted root (pass) and checks each
check's observed values; `governance.r6_selfcheck_planted` plants the four preflight defects.

**Acceptance Scenarios**:

1. **Given** a clean planted root with an evidence-build record and matching binaries, **When** preflight runs,
   **Then** every preflight check passes and the outcome is `pass`.
2. **Given** a changed entry text, **When** preflight runs, **Then** `entry_hashes` fails naming the entry.
3. **Given** a changed fixture manifest, **When** preflight runs, **Then** `fixture_manifest` fails.
4. **Given** a studio CLI swapped for another program, **When** preflight runs, **Then** `evidence_build` fails naming
   the CLI.
5. **Given** a probe that connects to a non-loopback address, **When** preflight runs, **Then** `outbound_probe` fails
   naming the endpoint.
6. **Given** a failed preflight inside `run-all`, **When** it finishes, **Then** no entry ran and the summary outcome is
   `selfcheck_failed` (exit 0).

---

### User Story 2 - Postflight refuses an incomplete or untidy run (Priority: P1)

**Why this priority**: a missing MDE, a missing outcome, an uncounted exclusion or a stray file would make the evidence
claim more than it shows.

**Independent Test**: `governance.r6_selfcheck_postflight` runs postflight on a clean planted run (pass);
`governance.r6_selfcheck_planted` plants the four postflight defects.

**Acceptance Scenarios**:

1. **Given** a clean planted run, **When** postflight runs, **Then** every postflight check passes.
2. **Given** a result without an MDE or without an outcome, **When** postflight runs, **Then** `results_complete` fails
   naming the entry.
3. **Given** an exclusion record in an attempt log that the result does not count, **When** postflight runs, **Then**
   `attempt_logs` fails naming the entry.
4. **Given** a file in the run folder outside the declared outputs, **When** postflight runs, **Then**
   `outputs_declared` fails naming the file.

---

### User Story 3 - Every planted defect fails the right check (Priority: P1)

**Independent Test**: `governance.r6_selfcheck_planted` builds the planted report (one row per defect: the check that
failed, the outcome, the exit code) in a scratch file and requires all eight rows correct; `--write-report` refreshes the
committed `planted-report.json`.

**Acceptance Scenarios**:

1. **Given** each of the 8 planted defects (changed entry, changed fixture, swapped binary, result without MDE, missing
   outcome, unlisted exclusion, stray output file, outbound attempt to a non-loopback address), **When** the self-check
   runs, **Then** exactly the expected check fails, the outcome is `selfcheck_failed` and the exit code is 0.
2. **Given** the clean synthetic run, **When** the self-check runs, **Then** the outcome is `pass`.

### Edge Cases

- A run folder without summary.json (killed run): postflight `results_complete` fails ("no summary"), never an exit 3.
- A standalone preflight on a run folder without selfcheck.json: the fixture check compares with the evidence-build
  record only (or records the hash in a development run).
- The poller cannot read the endpoint tables: `outbound_probe` fails with the error (never a silent pass).
- An entry recorded `not_run`, `blocked_by` or `entry_hash_mismatch` needs a reason and no result folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `evidence.py selfcheck <run-dir> [--phase pre|post|all]` MUST run the named checks and write
  selfcheck.json (and selfcheck-probe.json when the probe ran) into the run folder; `run-all` MUST run preflight before
  any entry and postflight after the last.
- **FR-002**: Preflight MUST verify the frozen entry hashes, the fixture manifest hash (R6-004), the R6-230 evidence
  build by `--version --json` fields (R6-003; binary sha256 informational only) and zero outbound connections during a
  probe run measured out of process every 100 ms with a bound-socket sweep and loopback-only binding as secondary
  checks.
- **FR-003**: Postflight MUST verify complete results (outcome, interval member, MDE, or a reason), complete attempt logs
  with counted exclusions, listed deviations and no file outside the declared outputs.
- **FR-004**: selfcheck.json MUST hold one line per check with phase, check, status, detail and observed values, and an
  overall `outcome` `pass` or `selfcheck_failed`; it MUST hold no timing, no home-directory path and no credential.
- **FR-005**: A failed preflight MUST stop `run-all` before any entry runs; any failed check MUST make the summary
  outcome `selfcheck_failed`. One exception keeps MG-786's passed behaviour: an `entry_hashes` failure that is only a
  stale entry hash (no registry problem) does not stop the run; that entry is `entry_hash_mismatch`, the others run, the
  summary outcome is `entry_hash_mismatch` and selfcheck.json still records the failed `entry_hashes` line.
- **FR-006**: Exit codes MUST be the R6-061 classes only (0, 2, 3, 5); a verdict is never an exit code and no new exit
  code is added.
- **FR-007**: The self-check MUST be offline and spend 0 USD; the planted outbound attempt MUST stay on the host.

### Key Entities

- **Check line**: phase, check, status, detail, observed.
- **Planted report** (`tests/r6/pipeline/selfcheck/planted-report.json`): defect, expected check, failed checks, outcome,
  exit code, ok.

## Success Criteria *(mandatory)*

- **SC-001**: 8 of 8 planted defects fail exactly their expected check with outcome `selfcheck_failed` and exit 0.
- **SC-002**: The clean synthetic run has outcome `pass`.
- **SC-003**: 0 entries run after a failed preflight.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_selfcheck_preflight|governance\.r6_selfcheck_postflight|governance\.r6_selfcheck_planted)"` passes.

## Assumptions

- Before MG-769 there is no evidence-build record in the repository; the tests plant one for the slot's binaries.
- The probe covers the studio CLI process itself; entry runs reach the network only through the same binaries, which
  E15 measures per command.
