# Feature Specification: run_experiment.py and studio.py become thin wrappers over `mg_evidence run` and `mg_evidence op`

**Feature Branch**: `feat/mg-962-965-equiv-removal` (groups OD and R, MG-960..MG-965, one chain group)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-963 run_experiment.py and studio.py become thin wrappers over `mg_evidence run` and
`mg_evidence op` (group R, Round 7). run_experiment.py keeps argument parsing and the thin context object; studio.py
keeps the generated studio client and forwards operator commands; row O9 contracts; research.r7_runner_slim,
governance.r7_no_duplicate_checks; removal only after MG-962 committed."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-963 (group R), section 2 ("Python that
remains") and conditions (a), (b), (g). Acceptance source: research's docs/lab/paper/v2/equivalence-checklist.md
section 1 (conditions 1-10) and section 5 (rows O2, O3, O4, O9, O10, 5.3, 5.5); the run contracts of MG-951/MG-952 and
the op contracts of MG-956..MG-959; the owner rule that old Python is removed only after its equivalence is proven.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A researcher still runs an entry the same way (Priority: P1)

A researcher or the run-all orchestrator runs `python -I scripts/experiments/run_experiment.py Exx --dry-run --dev-bin
DIR` (or any other form the runbooks, evidence.py and the tests use). The script parses the arguments and hands the
run to `mg_evidence run`, which creates the run folder, runs the preflight checks, keeps songs, validates and renders
the result and writes the manifest. For the analysis step, `mg_evidence run` starts `run_experiment.py analysis-step`,
which loads the entry's analysis.py and gives it the thin context object whose calls go to `mg_evidence run step` and
the studio client. Arguments, exit codes, stdout and stderr are as before.

**Why this priority**: every entry and the whole run-all pipeline go through this file; any changed contract changes
every run of record.

**Independent Test**: run every M-wave equivalence test and the runner refusal cases with the slim file in place; all
stay green, and old vs new outputs compare identical apart from the declared 5.3 fields.

**Acceptance Scenarios**:

1. **Given** the slim run_experiment.py, **When** each `research.r7_equiv_eNN` test and each `research.r6_eNN` test runs,
   **Then** it passes unchanged (or with the load-path-only change its own migration feature already made).
2. **Given** each runner refusal (bad entry id, `--bin-root` with `--dev-bin`, a recorded result exists, preflight
   faults), **When** it runs old and new, **Then** exit code, message form and record are the same.
3. **Given** a development dry run of a migrated entry, **When** old and new run, **Then** run folder, result.json,
   manifest.json (apart from `scripts_r6_sha256` and other declared 5.3 fields), songs and recorded listing compare
   identical through `mg_evidence equiv`.

---

### User Story 2 - The operator wrapper forwards to the executable (Priority: P1)

Anyone who still types `python -I scripts/experiments/studio.py op <verb> ...` gets exactly what `mg_evidence op <verb>`
gives: the same JSON envelope on stdout, message on stderr and exit code. studio.py keeps the typed client (Client,
StudioError, the generated `api` block and `client-api write|check`) that experiment scripts import.

**Why this priority**: recorded transcripts, older notes and experiment run.py files use the old command and the
client; the operator logic must live in one place only.

**Independent Test**: run op plan, run, status, verify, replay, report, new-experiment and freeze through studio.py and
through mg_evidence on development sessions and planted copies; outputs equal.

**Acceptance Scenarios**:

1. **Given** a development session and its planted copies (flipped byte, reordered, dropped, appended line), **When**
   `studio.py op verify` and `op replay` run, **Then** verdicts, chain heads, rejection classes and line numbers equal
   the previous studio.py's and mg_evidence's.
2. **Given** a secret-like argument, **When** it is passed to `studio.py op ...`, **Then** it is refused before any
   call exactly as before (exit 5, value never printed).
3. **Given** an experiment run.py that imports `from studio import Client, StudioError, api`, **When** it runs, **Then**
   the client works unchanged.

---

### User Story 3 - No check lives in two places (Priority: P2)

A maintainer runs `governance.r7_no_duplicate_checks` and `governance.r7_thin_wrappers`: no preflight check, result
validation, wording guard, transcript chain, replay normaliser, lint or rendering is implemented both in mg_evidence
and in run_experiment.py or studio.py.

**Why this priority**: two copies of a check can drift; the record would depend on which path ran.

**Independent Test**: the two CTests on the repository (pass) and on planted copies (a planted copy of a moved function
in run_experiment.py fails both).

**Acceptance Scenarios**:

1. **Given** the slim files, **When** `governance.r7_thin_wrappers` runs, **Then** it reports no logic site in
   run_experiment.py and in studio.py outside the client region.
2. **Given** a planted run_experiment.py copy that still defines `validate` or `wording_problems`, **When**
   `governance.r7_no_duplicate_checks` runs on it, **Then** it fails naming the function and its C++ owner.

---

### Edge Cases

- A function with no C++ home yet (for example the C16 bound-process poller `poll_process`, `endpoint_rows`,
  `bound_rows`, if its migration feature kept it in Python): it is not removed; it stays with a named exemption in
  tests/governance/r7/thin_wrappers_retained.txt (reason and owning feature), and the equivalence report says so.
- A test imports a removed function in process (tests/r6/r7/test_helpers.py, tests/r6/e17/test_e17.py and the other
  importers listed in the plan): the test is either already converted by its harness group, or points at the
  `mg_evidence equiv export --old-rev` oracle export with a load-path-only diff (as the M-wave entry tests do), or the
  function stays as a named exemption; it never silently loses its subject.
- evidence.py imports run_experiment helpers (`RESULTS, git, read_json, scripts_sha256, sha256, sha256_lf, ...`): those
  names keep working until MG-964 slims evidence.py; if a name is removed here, evidence.py's import is changed in the
  same commit to the mg_evidence call or the oracle export, and its tests stay green.
- Behaviour `mg_evidence run` adds that run_experiment.py never had (MG-951's secret-like refusal on every argv,
  MG-908): a declared addition listed in the path-map proposal before merge; the O9 cases that trigger it are compared
  new-only against the MG-951 contract and excluded from old == new by id, never silently (studio.py already refused
  secret-like arguments, so its cases stay old == new).
- `RUNNER_VERSION` (`r6-runner/1.0.0`, part of every reuse key and of frozen.json's `runner_version`): unchanged in value
  and still importable from freeze.py.
- A runbook or note still calls studio.py's op: forwarded, never a different behaviour.
- `MG_OP_PYTHON`: the forwarder sets it to its own interpreter, as MG-956 expects.
- `mg_evidence` not found: the wrapper exits 3 with a message naming the expected location; it never falls back to old
  Python logic.

## Clarifications

### Session 2026-12-07

- Q: What may remain in run_experiment.py? -> A: Argument parsing for every existing form (entry run, prereg form,
  `analysis-step`, `deviations` and `deviation-summary`), locating and starting mg_evidence (`run`, `run step`), the
  `analysis-step` loader that imports eNN/analysis.py, and the thin context object whose methods (`studio`, `keep_song`,
  `song_path`, `recorded`, `exclude`, `note`, `declare`, the MG-909 stats helpers `S`, `paired_test`,
  `one_sample_test`, `proportion_test` and their row readers) each build an argv for `mg_evidence run step` or a studio
  call and return its parsed answer. Nothing that hashes, validates, renders, writes manifests or polls processes, save
  named exemptions (reversible lead decision within the plan scope).
- Q: How is `mg_evidence` located? -> A: `--evidence-bin DIR` if given, else the `MG_EVIDENCE` environment variable, else
  the same build folder rules the runner already uses for midigenesis_ws (`--dev-bin`/`--bin-root` folder, then the
  repository's build trees); absent: exit 3. The rule is written into the O9 contract and tested.
- Q: What does `governance.r7_no_duplicate_checks` compare? -> A: A fixed list of moved function names per file
  (run_experiment.py: validate, wording_problems, render_md, deviation_findings, deviation_report, check_evidence_build,
  version_json, read_recorded, call_log_difference, Run; studio.py: Session, verify_v0, schema_problem, value_problem,
  Normalizer, replay_step, op_plan..op_freeze bodies, secret_like, lint_experiment, lint_file), each with its C++ owner; the check fails if a
  listed name is still defined in the Python file (a forwarding stub of the same name with no body logic is allowed
  only if listed as a stub: its moved.txt row carries `stub`, and its body is one return of the forwarding call). A cmake -P script (reversible lead decision).
- Q: Where do `deviations <run_dir> [--write]` and `deviation-summary <run_dir>... [--out FILE]` go? -> A: MG-952 moves
  the generated deviation section into the run finish but defines no standalone verb. If mg_evidence offers
  `run deviations` and `run deviation-summary` when implement starts, the two subcommands forward there and
  deviation_findings and deviation_report stay on the moved list; otherwise deviation_main, deviation_findings,
  deviation_report, run_inputs, render_section, merge_section and render_summary stay as named exemptions (owner: a
  later feature) and leave the moved list, and the O9 cases for the two subcommands compare old against the kept code
  (reversible lead decision).
- Q: What is `research.r7_runner_slim`? -> A: A CTest (cmake -P driver, registered where midigenesis_ws and mg_evidence
  exist) that runs the runner refusal cases and one development dry run of each M1 entry (E02, E06, E17, E29, E59) old
  (oracle export at the pre-MG-963 revision) vs new, compares with `mg_evidence equiv compare`, runs the O9 exit-code
  cases for run_experiment.py and studio.py op, and prints `r7_runner_slim: OK` only when all match and its planted
  failing case (a wrapper argument the old script refuses with exit 2) fails in both.
- Q: When may the removal start? -> A: As MG-962's `Removal gate:` line says (clarification of 2026-12-08 below).
- Q: Does starting a process per context call make runs too slow? -> A: A bound is set: a development dry run of each M1
  entry through the slim runner takes at most 2x the old wall time on the same machine, measured in
  `research.r7_runner_slim` and written to its log (not a pass condition on timing noise below 60 s; reported).
- Q: Is the feature small enough for one 3-hour slot? -> A: Estimated at about 5 h (run_experiment.py 1,645 lines and
  studio.py 2,147 lines, plus importer dispositions). Proposed split for the lead (cycle-time rule 7): MG-963 part 1
  run_experiment.py with research.r7_runner_slim, part 2 studio.py forwarding with the op O9 cases;
  governance.r7_no_duplicate_checks goes with part 1 and gains the studio.py list in part 2. Until the lead splits it,
  tasks are ordered so part 1 can merge alone.

### Session 2026-12-08 (slot-1 group agent, reversible lead decisions)

- Q: The removal gate. -> A: MG-962 (equivalence-report.md, `Removal gate:` line): removal may start once the report
  has a row for every entry, a hex `Path-map commit:` and a passing `governance.r7_equivalence_report`; every oracle is
  a git export (`mg_evidence equiv export --old-rev`), so removing head code loses no proof. MG-963 is recorded `pass`
  only after the report is `complete`. This replaces "only when the report is complete" (FR-004 below).
- Q: Do `mg_evidence deviations` and `mg_evidence deviation-summary` exist? -> A: Yes on main 23a10f5ba
  (tools/evidence/deviations.cpp, runner_commands.cpp; MG-915 path-map row c4cffbeea), with the same arguments
  (`RUN_DIR [--write]`, `RUN_DIR... [--out FILE]`). The two subcommands forward there and the deviation functions are on
  the moved list.
- Q: How many in-process importers does the removal touch? -> A: Counted on 23a10f5ba: about 45 test files import
  run_experiment from the repository head (tests/r6/eNN/test_eNN.py and test_eNN_entry.py, tests/r6/r7/*,
  tests/r6/runner/*, tests/evidence/entries/m4/equiv_m4.py, tests/evidence/runner/runner.cmake's embedded script,
  tests/r6/evidence_build/*) and scripts/experiments/evidence.py imports nine names. The new-side entry tests also use
  the in-process `Context` and `S` helpers. Disposition order: (1) the old tests that check the oracle's behaviour load
  run_experiment from an oracle export at the pre-MG-963 revision (load-path-only diff, FR-010); (2) tests of the new
  side keep `Context`/`S` (kept, FR-002); (3) any remaining name stays as a named exemption until its importer is
  converted. Removal of a name happens only in the commit that disposes of all its importers.
- Q: Is the size still one feature? -> A: No: the importer count makes part 1 alone about a full slot. The record stays
  MG-963 (plan sub-id MG-963b for studio.py, ledger next_action); the tasks keep part 1 mergeable alone and, within part
  1, the forwarding of the command forms (no importer impact) before the name removals.
- Q: Where do old tests load the old runner from once names leave the head? -> A: From a CTest fixture
  `evidence.r7_oracle_runner` that exports scripts/experiments at the revision in tests/r6/runner/slim/old_rev.txt
  (`mg_evidence equiv export`), exposed as `MG_R7_ORACLE_RUNNER`; the existing entry_plant helper puts that export first
  on sys.path when the variable is set (one load-path line per test, no assertion changed).
- Q: What does the entry form print when `mg_evidence run` refuses or is absent? -> A: mg_evidence's own stdout,
  stderr and exit code, passed through unchanged; absent mg_evidence is exit 3 with
  `error: mg_evidence not found (looked in: <list>)` on stderr (O9 contract, one planted case).



### Functional Requirements

- **FR-001**: run_experiment.py MUST keep every command-line form it has today (entry run options, prereg form,
  `analysis-step`, and any other subcommand a runbook, evidence.py or a test calls) with the same arguments, exit codes,
  stdout and stderr contract, and hand the work to `mg_evidence run` and `mg_evidence run step`.
- **FR-002**: run_experiment.py MUST keep the thin context object the per-entry analysis scripts use, with the same
  method names, arguments and return shapes; each method only builds an argv, starts mg_evidence or a studio program,
  and returns the parsed answer.
- **FR-003**: studio.py MUST forward every operator verb (plan, run, studio, status, verify, replay, report,
  new-experiment, freeze) to `mg_evidence op` with the same arguments, setting `MG_OP_PYTHON` to its own interpreter, and
  pass through stdout, stderr and the exit code unchanged; it MUST keep the client region (from the `# --- client (MG-752)` marker line through `# END generated studio api`: Client, StudioError, the
  generated `api` block and `client-api write|check`) unchanged.
- **FR-004**: The removal MUST start only after MG-962's removal gate holds (every entry row, hex path-map commit,
  passing check); every removed function MUST have a path-map row (orchestration section or the MG-962 consolidated
  rows) and its owning C++ feature's equivalence row; a function without one stays as a named exemption. The feature is
  recorded only after the report is `complete`.
- **FR-005 (row O9)**: For every path the runbooks, the r6 skills, evidence.py and the tests call on the two files, one
  planted case per exit code (0, 2, 3, 5, 7; 1 listed with its reason) MUST give the same exit code, error code and
  output form old and new.
- **FR-006 (rows O2, O3, O4, O10)**: Runner refusals, the seven preflight checks and three result faults, op verify and
  replay verdicts on planted transcripts, and the recorded-input refusals (unlisted file, hash mismatch, other run id,
  missing file, extra or reordered call) MUST give the same records old and new.
- **FR-007 (5.3)**: Only declared code-identity fields may differ: manifest `scripts_r6_sha256` and `driving_clean`
  (MG-907), runner-run.json `command` (MG-952), and any field this feature declares in the path-map proposal before
  merge; `runner_version` MUST stay `r6-runner/1.0.0`.
- **FR-008 (condition 10)**: Every key the wrappers read from mg_evidence output (envelope `result`, `error`, outcome
  line, step answers) MUST be classed required or optional from the C++ emitter with file:line; optional keys keep the
  old default exactly; a missing required key fails with exit 5 naming the key and the file; the equivalence log lists
  every old silent default of the removed Python (`.get(..., default)`, `(x or {})`) as required or optional; a
  required-key failure in a run of record means fix and rerun, never exclusion.
- **FR-009 (condition 5)**: Each raise of the removed Python (Refusal, RecordedRefusal, OpError, ValueError,
  RuntimeError) MUST map to the same technical_failure, refusal or usage record and exit code from mg_evidence; the map
  is in the equivalence log.
- **FR-010**: Every in-process importer of a removed name (tests and scripts) MUST be converted, pointed at the oracle
  export with a load-path-only diff, or keep the name as a named exemption, in the same commit; no test is deleted or
  weakened.
- **FR-011**: `governance.r7_thin_wrappers` (MG-961; a logic site is any construct its contract classes as logic, for
  example a hash, validation, rendering, manifest write or process poll) MUST report no logic site in run_experiment.py and in studio.py outside the
  client region (named exemptions apart).
- **FR-012**: `governance.r7_no_duplicate_checks` MUST fail when a listed moved function is still defined in the Python
  file, print `r7_no_duplicate_checks: OK` only on a clean pass with its planted copy failing, and use
  FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `.
- **FR-013 (OK-line rule)**: `research.r7_runner_slim` MUST print its OK line only when every comparison is identical (or
  a declared 5.3 field) and its planted failing case failed; FAIL_REGULAR_EXPRESSION is set.
- **FR-014 (inputs)**: All comparisons MUST use development dry or mock runs, development transcripts and planted
  copies, and synthetic experiments only; never `--bin-root` in tests, registered inputs, the holdout, its backup or the
  sealed briefs; nothing walks out/.
- **FR-015 (registration)**: frozen.json, its pinned files (claim-table rules, multiplicity registry, entry texts) and the
  deviation-log registration rows MUST stay byte-identical; freeze.py, stats.py, theory_reference/ and citations.py are
  not edited; RUNNER_VERSION is unchanged; any Python file pinned by hash (prereg.lock.json pins
  docs/lab/experiments/<name>/run.py) stays byte-identical (owner 2026-12-07: "dont touch the experiment
  regrestration").
- **FR-016 (build split)**: The two governance checks need no build target, no Python and no network;
  `research.r7_runner_slim` is registered only where midigenesis_ws and mg_evidence exist; mg_evidence stays Qt-free.

### Key Entities

- **Command form**: file, subcommand, options, exit codes, output contract.
- **Context method**: name, arguments, return shape, mg_evidence call it maps to.
- **Moved function**: Python file, name, C++ owner (feature and command), equivalence row, path-map row.
- **Named exemption**: file, name, reason, owning feature.
- **Importer**: file, imported names, disposition (converted, oracle export, exemption).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of `research.r7_equiv_*` and `research.r6_e*` tests pass with the slim files.
- **SC-002**: Every command form of the two files has one planted case per listed exit code, and 100% match old and new.
- **SC-003**: 0 logic sites in run_experiment.py and in studio.py outside the client region, named exemptions apart.
- **SC-004**: 0 moved functions defined in both mg_evidence and the Python files.
- **SC-005**: 0 bytes change in frozen.json, its pinned files and the deviation-log registration rows; RUNNER_VERSION
  unchanged.
- **SC-006**: A development dry run of each M1 entry through the slim runner takes at most 2x the old wall time
  (enforced when the old run took at least 60 s; shorter runs are logged only).

## Assumptions

- MG-950..MG-952 (run-all, run, rendering), MG-956..MG-959 (op), MG-910, MG-914 and MG-962 are merged before implement.
- The harness groups HA-HC may convert some in-process importers first; whichever lands first, FR-010 holds.
- The client region stays Python by plan section 2 and is out of scope of the slimming.
- run_experiment.py lines remaining after slimming are expected to be a few hundred (parsing, context, forwarding); no
  line target is set here (the script-size check of MG-965 covers eNN/analysis.py only).
