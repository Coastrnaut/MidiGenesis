# Feature Specification: `mg_evidence preflight` and `mg_evidence result check` (MG-915)

**Feature Branch**: `feat/mg-913-916-corpus-runner-build`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-915 (round7-plan.md, group G6): port of the run_experiment.py checks, result
validation, wording guard and evidence.py wording lint, the deviation report and the E15 out-of-process endpoint
poller to the repository's C++ evidence tool, with equivalence shown on planted run folders only.

## Clarifications

### Session 2026-12-07

- Q: How does preflight learn whether the driving tree is clean? → A: It runs the two read-only git queries run_experiment.py runs (`rev-parse HEAD`, `status --porcelain`) on `--root` through the tool's process helper; no git means "not a git tree".
- Q: Where does the cluster-count gate get the cluster counts an analysis drew? → A: From the caller: `result check --clusters N[,N...]` (the run driver records them); without `--clusters`, or for a non-confirmatory entry, no cluster_count step is recorded.
- Q: Which exit does a preflight refusal give? → A: 7 (refused) with the report (outcome refused, refusal {code, reason}) still printed, as run_experiment.py returns EXIT_REFUSED; a passing preflight exits 0; usage 2, unreadable inputs 3.
- Q: How does the poller observe the measured process? → A: `mg_evidence_poll run [--timeout S] -- <command...>` starts the command itself after the poller is ready (chore C16: the poller starts first) and reports the command's exit code with the endpoints; `mg_evidence_poll self-test` runs the planted loopback and bound-only children.
- Q: Does a dry-run preflight start the CLIs? → A: Yes, only to describe them: with `--dev-bin` or `--bin-root` it records each present CLI's `--version --json` report as provenance and checks nothing, as run_experiment.py does in dry mode.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Preflight an experiment entry before it runs (Priority: P1)

An operator (the evidence pipeline, later the `mg_evidence run --entry` driver of MG-951) asks whether an experiment
entry may run: the frozen entry hash and multiplicity registry, the analysis module, the claim-table rules, the
evidence build (each studio CLI's version report against the evidence-build record), the fixture manifest, the clean
driving tree and the validated-methods gate (with its pre-named fallback). The tool reports every step with status
pass, fail or skipped and its detail, and on the first failure the refusal code and reason, exactly as
run_experiment.py records them.

**Why this priority**: the seven checks are the guard between a registered run and the evidence; MG-951 and MG-950
cannot move off Python without them.

**Independent Test**: on planted repositories (a dev entry, a changed entry, a broken registry, a missing analysis,
unfrozen rules, a wrong build, a fixture mismatch, a dirty tree, an unvalidated method with and without a fallback)
the step list and the refusal equal run_experiment.py's for the same inputs.

**Acceptance Scenarios**:

1. **Given** a planted repository whose entry hash, Index hash and frozen hash agree, **When** preflight runs in dry
   mode, **Then** entry_hash, multiplicity_registry and analysis_module pass, claim_table_rules, evidence_build,
   fixture_manifest and clean_tree are skipped with run_experiment.py's dry-run details, and method_gate is checked
   or skipped as the entry's weight says.
2. **Given** a changed entry text, **When** preflight runs, **Then** it stops at entry_hash with refusal
   `freeze_mismatch` and run_experiment.py's reason text.
3. **Given** registered mode with a binaries folder whose CLI reports a different source commit, **When** preflight
   runs, **Then** evidence_build fails with `wrong_build` and the reason names the CLI, the configuration and both
   values as run_experiment.py does.
4. **Given** a confirmatory entry naming a method that validated_methods.json does not mark validated, **When**
   preflight runs without the fallback option, **Then** method_gate fails with `method_not_validated`; with the
   fallback option and a pre-named fallback, it passes and records the deviation text.

---

### User Story 2 - Validate an analysis result and its wording (Priority: P1)

After an analysis, the operator checks result.json against the entry (outcome vocabulary, raw-p-only rule and
registry keys, the primary block, the interval, p_raw and MDE rules, the cluster-count gate) and result.md against the
wording guard (overclaim, unadjusted "significant", a null result without a margin or MDE). The evidence.py wording
lint runs the same guard over named files or every result.md under the results folder.

**Why this priority**: result validation and the wording guard decide whether a result is recorded (row O3) and
whether its text is publishable (row O5).

**Independent Test**: planted results (valid support, missing primary, adjusted p, p-value without a registry key,
not_estimable without coverage, non-confirmatory mde statement) and planted result.md texts (each rule, the quoted
consequence exemption) give run_experiment.py's problem lists and evidence.py's exits.

**Acceptance Scenarios**:

1. **Given** a planted result with an adjusted p anywhere, **When** result check runs, **Then** the problem list
   equals run_experiment.py validate()'s, in the same order and wording.
2. **Given** a result.md with "no difference" and no "equivalent within" in the paragraph, **When** the wording check
   runs, **Then** it reports line, rule `overclaim` and the matched text as wording_problems does.
3. **Given** the wording lint over a folder, **When** one file has a violation, **Then** the exit is 5; an unreadable
   named file gives 3; a clean set gives 0.

---

### User Story 3 - Deviation report of a run folder (Priority: P2)

The operator reports the deviations of a run folder (manifest, attempts, result, the entry's declared.json) as the
midigenesis.r6.deviations.v1 document with the D1..D10 and X1..X6 findings, counts by severity, not-declared and
not-checked lists and the registry statement, and the multi-run summary.

**Why this priority**: the deviation report is read by the paper's evidence tables; its port completes the runner's
check set before the run driver moves.

**Independent Test**: planted run folders that trigger each finding class give the same report as
`run_experiment.py deviations <run_dir>`; the summary of several folders equals `deviation-summary`.

**Acceptance Scenarios**:

1. **Given** a planted run folder with a sequence gap in attempts.jsonl, **When** the deviation report runs, **Then**
   finding D7 appears with run_experiment.py's severity and text.
2. **Given** a folder without a readable manifest, **When** the report runs, **Then** the exit is 3.

---

### User Story 4 - Out-of-process endpoint poller for E15 (Priority: P2)

E15 measures that a studio process opens no network endpoint. A separate poller program samples the machine's TCP and
UDP endpoint tables by owner process id at 100 ms while the measured process runs, plus the slower bound-socket sweep
once a second, and reports every endpoint seen. On a platform without such tables it reports `not_supported`, never an
empty (zero endpoint) observation.

**Why this priority**: the E15 migration (MG-948) needs the poller; it is the only part that touches network state,
so it stays out of the evidence tool itself.

**Independent Test**: the poller's self-test starts a planted child that opens a loopback listening socket and a
bound-only socket, and the report lists both with the child's process id; on a non-Windows build the poller exits with
outcome `not_supported`.

**Acceptance Scenarios**:

1. **Given** a planted child that listens on a loopback port for two seconds, **When** the poller observes it,
   **Then** the report holds a TCP listen row for that port and the child's pid, sampled at the frozen 100 ms interval.
2. **Given** a planted child with a socket bound but not listening, **When** the poller observes it, **Then** the bound
   sweep reports it.
3. **Given** a non-Windows build, **When** the poller runs, **Then** it exits with outcome `not_supported` and no
   endpoint list.

### Edge Cases

- The entry id is not of the form Exx or not registered: usage exit 2, as run_experiment.py.
- `--bin-root` and `--dev-bin` together: usage exit 2.
- The experiments file, frozen.json or validated_methods.json missing or not JSON: run_experiment.py treats a missing
  frozen.json as empty and a missing validated_methods.json as no validated method; the port does the same.
- The driving tree is not a git tree: clean_tree records "not a git tree" (registered mode refuses with dirty_tree).
- A CLI's `--version --json` does not start or prints no JSON: evidence_build fails with run_experiment.py's
  `wrong_build: <name> <cfg> --version --json <detail>` reason.
- A result.md with CRLF line endings: lines are counted after CRLF to LF, as wording_problems.
- The cluster-count gate without recorded cluster counts (non-confirmatory or no bootstrap): no step is recorded.
- The poller cannot read a table (access or API failure): it reports `poller_unavailable` with the reason, never zero.
- A preflight in registered mode is never run by the tests on registered inputs: the planted repositories hold only dev
  entries and synthetic records.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence preflight --entry Exx [--root DIR] [--bin-root DIR | --dev-bin DIR] [--dry-run] [--mock] [--use-fallback]` MUST run, in run_experiment.py's order, the steps entry_hash,
  multiplicity_registry, analysis_module, claim_table_rules, evidence_build, fixture_manifest, clean_tree and
  method_gate, recording each as {step, status pass|fail|skipped, detail} with run_experiment.py's detail texts, and
  stop at the first failure with its refusal code and reason (freeze_mismatch, analysis_missing, rules_not_frozen,
  wrong_build, fixture_mismatch, dirty_tree, method_not_validated); a refusal exits 7 with the report printed, a pass
  exits 0. The clean-tree state comes from read-only `git rev-parse HEAD` and `git status --porcelain` on `--root`.
- **FR-002**: The mode MUST follow run_experiment.py: registered only with `--bin-root` and without `--dry-run` /
  `--mock`; otherwise dry, where the rules, build, fixture and clean-tree steps are skipped with their dry details.
- **FR-003**: The evidence-build step MUST compare, for every configuration the entry uses and every CLI the record
  lists, the CLI's `--version --json` fields sourceCommit, buildType, fpMode, qt and compiler (run_experiment.py
  VERSION_FIELDS) with the record, never the binary sha256, with run_experiment.py's reason texts.
- **FR-004**: The method gate MUST refuse a confirmatory entry's method that validated_methods.json does not mark
  validated, unless `--use-fallback` is given and the entry names a validated or `descriptive` fallback, in which case
  it passes and records run_experiment.py's deviation text.
- **FR-005**: `mg_evidence result check --entry Exx --result FILE` MUST return run_experiment.py validate()'s problem
  list (outcome vocabulary, raw-p-only and registry-key rules through the MG-914 freeze port, reason and coverage of
  not_estimable/not_run, primary block, estimate, mde, interval and p_raw rules) and, given `--clusters` counts, the
  cluster-count gate's reason against validated_methods.json (no step without `--clusters`); outcome `valid` or `invalid`, exit 0 for a check that ran.
- **FR-006**: `mg_evidence result wording FILE...` (and with no files every result.md under the results folder) MUST
  return wording_problems' rows {line, rule, text} per file, sorted by line, and exit 0 clean, 5 on any violation, 3
  when a named file cannot be read (evidence.py wording).
- **FR-007**: `mg_evidence deviations RUN_DIR` and `mg_evidence deviation-summary RUN_DIR...` MUST give
  run_experiment.py's deviation report (schema midigenesis.r6.deviations.v1) and summary text; exit 0 with or without
  findings, 2 usage, 3 an unreadable run folder; `--write` merges the section into the run's deviations.md as
  run_experiment.py does.
- **FR-008**: A separate poller program (`mg_evidence_poll run [--timeout S] -- <command...>`, which starts the
  command after it is ready, and `mg_evidence_poll self-test`) MUST sample the TCP and UDP endpoint tables (IPv4 and IPv6) by owner process id
  at the frozen 100 ms interval while a given command runs, plus the bound-socket sweep once a second, and report every
  endpoint seen with the method text, interval and sample count; on a platform without the tables it MUST report
  outcome `not_supported`; a table read failure MUST report `poller_unavailable`; it never reports an empty list as an
  observation it did not make. It exits 0 when a report was made (including not_supported), 2 on usage and 3
  when the command cannot start.
- **FR-009**: All output MUST be canonical JSON in the mg.evidence.cli/1 envelope with a schema under docs/cli/schema/,
  repository-relative paths only, and no clock, host or random draw except the poller's sample timestamps.
- **FR-010**: The evidence tool MUST stay Qt-free and network-free (the existing link guard); the poller is a separate
  executable and the only part that reads network state; neither opens a connection.
- **FR-011**: run_experiment.py and evidence.py MUST stay unchanged (their wrappers are MG-951 and MG-964).
- **FR-012**: Equivalence MUST be shown on planted and synthetic inputs only (dev entries, planted run folders and
  results, planted result.md texts), recorded in the feature's equivalence log (specs/915-mg-915-mg-evidence-preflight-and-result-check/equivalence.md) with the run_experiment.py and
  evidence.py outputs and path-map row proposals; never registered mode on registered inputs, never the holdout, no
  provider call.

### Key Entities

- **Preflight report**: entry id, mode, steps [{step, status, detail}], outcome pass|refused, refusal {code, reason},
  deviations (texts), provenance per configuration (dry: version reports of the present CLIs).
- **Result check**: problems [text], cluster reason (or none), outcome valid|invalid.
- **Wording report**: per file rows [{line, rule, text}], violation count, unreadable files.
- **Deviation report**: schema midigenesis.r6.deviations.v1, entry, entry_sha256, outcome, findings [{id, name,
  severity, ...}], counts {major, minor}, not_declared, not_checked, registry.
- **Poll report**: outcome observed|not_supported|poller_unavailable, interval_ms, method, samples, endpoints [{pid,
  proto, local, remote, state}], bound rows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted preflight case (at least 10: one per refusal code plus the dry pass and the fallback
  pass) the step list and refusal equal run_experiment.py's for the same inputs.
- **SC-002**: On every planted result and result.md case (at least 12) the problem lists, wording rows and exits equal
  run_experiment.py and evidence.py.
- **SC-003**: On planted run folders covering at least six finding classes the deviation report equals
  run_experiment.py's document key for key, and the summary text byte for byte.
- **SC-004**: The poller self-test sees the planted loopback listener and bound-only socket on Windows; a non-Windows
  build reports not_supported.
- **SC-005**: `ctest -R "^(evidence\.r7_preflight|evidence\.r7_result_check|evidence\.r7_endpoint_poller)$"` passes.

## Assumptions

- The MG-914 freeze port (entry parser, registry problems, rules hash, result p problems) is on the branch before
  implementation; MG-915 reuses it and does not re-port freeze.py.
- The MG-908 envelope, command registration, canonical JSON and process helpers of tools/evidence are reused.
- "The seven checks" are the plan's count of entry/registry, analysis, rules, build, fixture, clean tree and methods;
  the entry hash and the registry are one check with two recorded steps, as in run_experiment.py.
- The poller's Windows table reader may reuse the IP Helper layer of the offline probe (tools/repo_check), which is
  already allow-listed for that library.
- The analysis run itself (importing analysis.py, the Context, song keeping) stays in Python until MG-951.
