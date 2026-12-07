# Feature Specification: `mg_evidence run --entry`: the runner Context, run folder, checks and song keeping (MG-951)

**Feature Branch**: `feat/mg-950-952-orchestration-1`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-951 (docs/lab/engineering/rounds/round7/round7-plan.md, group OA). It moves the parts
of the run_experiment.py Context that do more than call the CLI into the evidence tool: the run folder, the seven
pre-analysis checks through `mg_evidence preflight` (MG-915), workspace import, the MCP and legacy routes, song keeping
with songs/index.csv, the endpoint poller hook, and result validation. The analysis step stays the entry's short
Python script, given a thin context object (the studio client and `write`) that forwards to these commands.
Acceptance is research's docs/lab/paper/v2/equivalence-checklist.md section 5: rows O3 and O10, inputs 5.1, record
identity 5.3, no-peek 5.5.

## Clarifications

### Session 2026-12-07

- Q: Does each forwarded studio call start its own short `mg_evidence run step` process, or does one long-lived helper serve all calls? → A: One short step process per call; it reads and appends the run folder's state files and exits. There is no daemon to hang or orphan, the studio call is itself a process, and the per-call cost is small next to a studio run.
- Q: Is the call file the analysis hands to a step scanned by the secret-like refusal? → A: No. The refusal (MG-908) applies to the command line, which holds only the run folder and the call-file path. The call file holds the same product arguments and request the Python Context passes today, and the request still reaches the studio on stdin, never in argv.
- Q: What happens to the transient RUN_OUT/.mg-run/ folder when a run is killed? → A: It stays until the next run into the same output folder, which removes it together with the earlier run files before starting. run-all's resume removes the whole entry folder before re-running it (MG-950). A finished run never leaves it behind.
- Q: Do entries that are not yet migrated also run through the forwarding context? → A: Yes. Every one of the 42 analyses runs through `analysis-step`. The forwarding context offers every attribute and method analyses use today: root, entry, mode, mock, seeds, out_dir, bin_dirs, fixture_manifest, songs_dir, run_id, fallback_active, methods_refused, notes, last_poll, calls, exclusions, seq, rel, short, song_path, keep_song, studio, workspace_import, mcp, legacy, recorded, exclude, log and check.
- Q: Does the analysis step import the statistics package the way the old runner did, so its call log and cluster counts are still collected? → A: Yes. The step clears stats.CALLS and stats.CLUSTER_BOOTSTRAPS before loading the module, as Run.analyze does, and reports them afterwards. The tool writes one `stats` attempt line per call and applies the cluster-count gate to the reported counts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run one entry through the evidence tool (Priority: P1)

The evidence operator, or run-all (MG-950), runs one registered entry with the options run_experiment.py takes today.
The tool:
- checks the arguments and the output folder;
- creates a run folder that never reuses another run's folder;
- starts attempts.jsonl and runs the seven pre-analysis checks;
- starts the entry's Python analysis step with a thin context;
- validates the analysis result (the cluster-count gate and the result rules);
- writes result.json and manifest.json.

The exit code and the outcome line are run_experiment.py's: 0 for a recorded outcome, 7 for not_run, 5 for an invalid
result, 2 for usage, 3 for io.

**Why this priority**: every entry of the evidence pack runs through this path. run-all (MG-950), the thin wrapper
(MG-963) and the runner harnesses (MG-972) all depend on it.

**Independent Test**: the wave 1 entries (E02, E06, E17, E29, E59) are run in dry mode by run_experiment.py and by the
evidence tool. They run on a planted root whose registered song folders hold synthetic songs from non-registered seeds,
together with the development fixtures. The run folders compare identical under `mg_evidence equiv`: attempts.jsonl,
recorded/, songs/ with index.csv, result.json and manifest.json, apart from the declared 5.3 fields.

**Acceptance Scenarios**:

1. **Given** a planted root and development binaries, **When** an entry runs in dry mode, **Then** the run folder
   name, attempts.jsonl, recorded/index.jsonl and its files, songs/index.csv and the kept songs, result.json and
   manifest.json equal run_experiment.py's for the same `--clock`.
2. **Given** an entry id that is not of the form Exx, or `--bin-root` together with `--dev-bin`, or bad `--seeds`,
   **When** the tool runs, **Then** it exits 2 with run_experiment.py's diagnostic.
3. **Given** a registered-mode output folder that already holds a result.json, **When** the tool runs, **Then** it
   refuses with exit 7 and run_experiment.py's text, and nothing is overwritten.
4. **Given** an analysis that raises an exception, **When** the tool runs, **Then** the outcome is not_run with reason
   `analysis_error: <ExceptionType>`, the deviation text names the exception's last line, and the exit is 7, as
   run_experiment.py records it.

---

### User Story 2 - The same checks and result validation (Priority: P1)

Each pre-analysis check and each result rule stops a run at the same place with the same problem code as the Python
runner. The seven checks are entry hash and registry, analysis module, claim-table rules, evidence build, fixture
manifest, clean tree, and validated methods. The result faults are an adjusted p in the raw field, an unknown registry
key, and a cluster count below the validated minimum.

**Why this priority**: row O3. These guards decide whether a result is recorded at all.

**Independent Test**: seven planted preflight faults and three planted result faults, each run by both runners, give
the same check list, refusal code, reason, outcome and exit.

**Acceptance Scenarios**:

1. **Given** one planted fault per preflight check, **When** both runners run, **Then** each stops at the same check
   with the same refusal code and reason (exit 7). The registered-mode faults (rules, build, fixture, clean tree) are
   planted on a synthetic root with a synthetic evidence-build record, never against the real one.
2. **Given** an analysis that returns a result with an adjusted p in the raw field or an unknown registry key, **When**
   both runners run, **Then** the outcome is not_run `invalid_result: ...` with the same problem list (exit 5).
3. **Given** an analysis that draws a cluster bootstrap below the validated minimum, **When** both runners run,
   **Then** the outcome is not_run `method_not_validated: cluster_bootstrap_ci below K clusters` (exit 7).

---

### User Story 3 - Recorded studio calls, routes and song keeping through the tool (Priority: P1)

Every studio call the analysis makes goes through the tool:
- the call is run from the configuration's folder;
- the attempt line is written;
- the stdout bytes are recorded in recorded/call-NNNN.json and listed in recorded/index.jsonl (row O10);
- any song the call wrote with `--out` is kept with its sources in songs/<arm>/<unit>_s<seed>.mid and listed in
  songs/index.csv.

Workspace import, the MCP route (one stdio host per batch) and the legacy `midigenesis` route write their attempt
lines the same way. A call with `poll` runs under the out-of-process endpoint poller (MG-915) and records its
endpoints. The analysis reads recorded files only through the tool, and the tool refuses unlisted, mismatched,
foreign-run and missing files.

**Why this priority**: row O10. This is the input-file contract the migrated entries rely on.

**Independent Test**: on the dev and synthetic runs of story 1, the call log (argv, order and count per unit) and each
recorded file are byte-identical to the in-process path. The planted recorded-input faults give the same
technical-failure record: an unlisted file, a hash mismatch, a file from another run id, a missing file, and an extra or
reordered call.

**Acceptance Scenarios**:

1. **Given** an analysis that makes N studio calls, **When** it runs through the tool, **Then** recorded/ holds N
   files whose bytes and listing lines (run_id, call, seq, path, sha256, program, config, argv, exit) equal the Python
   Context's.
2. **Given** a studio call whose `--out` is a .mid file with an .mgl `--input`, **When** it runs, **Then** the song and
   its source are kept with the same names, and index.csv has the same rows (file, kind, experiment, arm, unit, seed,
   model, sha256, command).
3. **Given** each planted recorded-input fault, **When** the analysis asks for the file, **Then** it gets nothing,
   and attempts.jsonl gets the same technical-failure line (source recorded_input, path, reason) as the Python Context.
4. **Given** a call with `poll`, **When** it runs, **Then** the attempt line holds `endpoints`, `poll` and
   `poller_start_attempts` from the out-of-process poller, and any poller start retry is noted for deviations.md.

---

### User Story 4 - Run a frozen research experiment (Priority: P3)

`mg_evidence run --entry docs/lab/experiments/<name>/prereg.md [--bin DIR]` runs a research experiment frozen by
`studio.py op freeze` (MG-752). It checks the three locked hashes and the fixture hashes, runs the experiment's run.py
once, and writes results/run.json, as run_experiment.py `--entry` does.

**Why this priority**: the thin wrapper (MG-963) must forward every run_experiment.py form. This form is small but
would otherwise be left without a native path.

**Independent Test**: a planted experiment folder with an intact lock, a changed run.py and a changed fixture gives the
same exits (0, 7 freeze_mismatch, 7 fixture_mismatch) and the same results/run.json in both runners.

**Acceptance Scenarios**:

1. **Given** a planted frozen experiment, **When** it runs, **Then** results/run.json (schema mg.r6.experiment.run/1)
   equals run_experiment.py's and the exit is 0 when run.py succeeds, 5 when it fails.
2. **Given** a run.py changed after freeze, **When** it runs, **Then** it exits 7 with the freeze_mismatch text and
   runs nothing.

### Edge Cases

- The registered entry is unknown: exit 2. The experiments file is unreadable: exit 3. The output folder cannot be
  written: exit 3.
- The analysis asks for a configuration without binaries: the analysis gets RuntimeError "no binaries for
  configuration X" (it is recorded as analysis_error: RuntimeError, as today).
- The analysis names a program that is not a studio CLI: the analysis gets ValueError (analysis_error: ValueError).
- A studio call times out: the attempt line records exit "timeout" and the call is still recorded (empty file), as
  today.
- A studio envelope is not JSON (crash, empty stdout): ok, error_code and envelope_sha256 are recorded as today (null
  or the sha256 of the bytes). This is not a missing key.
- A studio JSON envelope lacks the required key `ok`: technical failure (exit 5) naming the key and the recorded file
  (condition 10); a declared difference that shows only on planted inputs.
- The Python analysis step cannot start or dies without reporting (no interpreter, killed): the outcome is not_run
  `analysis_error: analysis_step_failed` with the exit status in the deviation text, exit 7. This is a declared new
  record with no Python analogue, because the old runner ran the analysis in its own process.
- A song name already taken: `_2`, `_3` suffixes, never overwritten. A song path already kept: not kept twice.
- Paths in every record are repository-relative, or a bare file name for paths outside the root; never a
  home-directory path.
- The transient state the tool shares with the analysis step lives in RUN_OUT/.mg-run/. It is removed before the run
  ends on every path, so the run folder holds exactly run_experiment.py's files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence run --entry Exx [--bin-root DIR | --dev-bin DIR] [--dry-run] [--mock] [--use-fallback]
  [--seeds LIST] [--out DIR] [--evidence-dir DIR] [--root DIR] [--clock T] [--python EXE]` MUST accept
  run_experiment.py's options (the entry is given with `--entry`), with its usage rules, diagnostics, mode rule
  (registered only with `--bin-root` and without `--dry-run` and `--mock`), output-folder defaults, the never-re-run
  refusal for registered results, and the removal of an earlier run's five run files from the output folder.
- **FR-002**: The tool MUST create the songs run folder out/experiments/E-NN/<stamp>[-n] from the start time (the
  `--clock` value or now), never reusing an existing folder, and start attempts.jsonl empty. The run id is the folder
  name.
- **FR-003**: The tool MUST run the seven pre-analysis checks through the MG-915 preflight library, in
  run_experiment.py's order and with its step details. It MUST write one `check` attempt line per step, stop at the
  first failure with the refusal code and reason, and carry the method-gate fallback state (fallback_active,
  methods_refused, deviation text) into the analysis step.
- **FR-004**: The tool MUST remove a stale raw.json and start the analysis step as `python -I
  scripts/experiments/run_experiment.py analysis-step --state RUN_OUT/.mg-run/state.json`. The interpreter is
  `--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH. The step loads the entry's analysis module, reports its declared DEVIATIONS through `run step declare`
  before calling analyze (the tool then writes deviations.md with the runner's own deviations first, as
  run_experiment.py does), gives it a
  forwarding context with the Python Context's attributes and methods, and reports the result, the exception (type
  name and last line), RAW_TABLE_NOT_REPRESENTABLE, the statistics calls (stats.CALLS, cleared before loading) and the cluster counts
  (stats.CLUSTER_BOOTSTRAPS, cleared before loading) to the tool, which writes one `stats` attempt line per call.
  Every one of the 42 analyses, migrated or not, runs through this step.
- **FR-005**: The forwarding context's methods MUST forward to `mg_evidence run step <kind> --run RUN_OUT --call
  FILE`. The kinds are studio, setup (workspace import), mcp, legacy, keep-song, song-path, exclude, note,
  recorded and declare (the analysis's DEVIATIONS before analyze). Each kind writes the same attempt line, recorded file, listing line and kept songs as the Python Context
  method of the same name. Call details travel in a JSON file, never in argv. Step state (seq, call count, kept songs,
  notes, exclusions) is kept in the run folder, so steps run one at a time in the analysis's order. Each call is one
  short step process, and the call file is not scanned by the command-line secret refusal (the request still goes to the
  studio on stdin).
- **FR-006**: The studio step MUST reproduce Context.studio: program allow-list (ValueError otherwise), configuration
  folder (RuntimeError otherwise), `studio <args> --json`, `--request -` with the sorted-key JSON request on stdin,
  the Qt path environment plus any perturbation env and cwd (the attempt line records only the label, the variable
  names and whether cwd was set), the timeout, the envelope fields, the recording step of MG-909 and song keeping from
  `--out`.
- **FR-007**: The setup, mcp and legacy steps MUST reproduce Context.workspace_import, Context.mcp (initialize,
  notifications/initialized, one tools/call per call, the grants recorded, answers matched by id, protocol errors and
  isError mapped to error codes) and Context.legacy, with the same attempt-line kinds and fields. None of them counts as
  a studio call.
- **FR-008**: A studio call with `poll` MUST run under the MG-915 out-of-process poller (`mg_evidence_poll run`). Its
  attempt line MUST hold `endpoints`, `poll` (without the method texts) and `poller_start_attempts`, with retries
  noted for deviations.md, as Context.studio with poll_process does. The poll block MUST be returned to the analysis
  as ctx.last_poll.
- **FR-009**: The recorded step MUST apply MG-909's read_recorded rules in their order (no manifest, unlisted, other
  run, missing, hash mismatch). On refusal it returns nothing to the analysis and appends the technical-failure line
  (kind technical_failure, source recorded_input, path, reason). The call-log check of MG-909
  (call_log_difference: an extra, missing or reordered call against an expected list) MUST report the same position,
  kind, expected and actual values.
- **FR-010**: After the analysis step the tool MUST apply the cluster-count gate and the result rules through the
  MG-915 `result check` library, in run_experiment.py's order (analysis error, cluster gate, invalid result). It MUST
  then write result.json (the entry fields added as `finish` adds them) and build the run manifest document (the
  run_experiment.py manifest with every field, including checks, studio_calls, exclusions, songs, recorded_inputs and
  the reuse key), and decide the exit code (0, 5 or 7 as run_experiment.py returns them). The rest of the finish is
  MG-952, run in run_experiment.py's order inside the same command: result.md, the wording guard, deviations.md with
  the generated report, raw_tables, writing manifest.json, the evidence-dir copy and the `outcome:` line. MG-951's
  run-folder comparison therefore runs on the group branch with MG-952 in place.
- **FR-011** (research condition 10): every key the tool reads from studio output MUST be classed required or optional
  from its emitter, with the src file:line in the contract:
  - Studio envelope: `ok` is required; `error.code` is optional.
  - MCP answer: `result` is optional; `result.isError` is required when `result` is present; `result.content[].text`,
    `result.structuredContent` and `error.message` are optional.
  - `--version --json` (manifest provenance): all six provenance keys are required.

  An optional key keeps the Python default exactly (absent means null or false as today). A missing required key in a
  JSON document MUST give a technical-failure record naming the key and the recorded file, and the run ends not_run
  with exit 5. In a run of record that means fix and rerun, never an exclusion. The equivalence report lists every old
  silent default with its class.
- **FR-012** (research condition 5): every raise of the old runner path MUST map to a matching record:
  - Refusal(code) maps to the same not_run reason and exit 7.
  - An analysis exception maps to analysis_error: <Type>, with RuntimeError and ValueError from the routes preserved by
    the forwarding context.
  - RecordedRefusal maps to the same technical-failure line.
  - An invalid result maps to exit 5.
  - The failure of the analysis step itself maps to the declared record of the edge cases.
- **FR-013**: `mg_evidence run --entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR]` MUST reproduce
  run_experiment.py entry_main: path rule (exit 2), lock missing (exit 7 not_frozen), locked hash changed (exit 7
  freeze_mismatch), fixture changed (exit 7 fixture_mismatch), run.py run once with a 3600 s timeout, results/run.json,
  and exit 0 or 5.
- **FR-014**: The tool MUST stay Qt-free and network-free (the mg_evidence link guard). The endpoint poller is the
  separate MG-915 program. Child processes and git run only through the existing process helper.
- **FR-015**: Equivalence MUST be shown only on allowed inputs (checklist 1.3 and 5.1):
  - dry runs on a planted root whose registered song folders hold synthetic songs from non-registered seeds, plus
    development fixtures and planted faults;
  - never registered mode on registered inputs, never the real R6-004 songs (an outcome would be computed on I inputs),
    never the holdout, its backup or the sealed briefs.

  The comparison MUST be mechanical (`mg_evidence equiv`, MG-907), and only the fields declared as code identity in
  the path map before merge may differ. The analysis MUST refuse recorded files without a manifest of the same run
  (5.5). The feature delivers the path-map rows, specs/951-mg-951-mg-evidence-run-entry-context/equivalence.md and the
  runner part of the orchestration section.
- **FR-016**: Verdict tests MUST print their OK line only on an ok outcome (or use FAIL_REGULAR_EXPRESSION). Each
  verdict test MUST include one planted failing-verdict case it expects to fail. Tests that start the studio CLI
  (midigenesis_ws) MUST be registered only where that target exists, because the Qt-free core build lacks it.
- **FR-017**: run_experiment.py MUST keep its current runner path unchanged as the oracle. Its only addition is the
  `analysis-step` subcommand (the forwarding context), so no new Python file is added. The thin wrapper is MG-963.

### Key Entities

- **Run state** (RUN_OUT/.mg-run/state.json, transient): entry id, mode, mock, seeds, out_dir, bin_dirs, fixture
  manifest, songs dir, run id, fallback_active, methods_refused.
- **Analysis report** (RUN_OUT/.mg-run/analysis.json, transient): result | exception {type, text}, deviations,
  raw_not_representable, stats_calls [{function, method}], cluster_bootstraps [int], notes.
- **Attempt line** (attempts.jsonl): seq plus the kind fields of check, call, setup, mcp, legacy, exclusion, stats
  and technical_failure (data-model.md).
- **Recorded listing line** (recorded/index.jsonl): run_id, call, seq, path, sha256, program, config, argv, exit.
- **Song index row** (songs/index.csv): file, kind, experiment, arm, unit, seed, model, sha256, command.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 5 wave 1 entries on the planted root, every compared run-folder file is identical old vs new
  apart from declared fields (0 undeclared differences).
- **SC-002**: 7 of 7 planted preflight faults and 3 of 3 planted result faults stop at the same check with the same
  code, reason and exit in both runners.
- **SC-003**: The call log and every recorded file match the in-process path on every compared run, and 5 of 5 planted
  recorded-input faults give the same technical-failure record.
- **SC-004**: The research-experiment form gives the same exit and results/run.json in 3 of 3 planted cases.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_run_entry|research\.r7_runner_context)$"`
  passes (2 of 2).

## Assumptions

- The MG-915 preflight, result check and poller, MG-909's recording step and read_recorded, and the M1 migrations
  (MG-930..934) are on main before this feature implements; MG-905's validated_methods rebinding decides the method
  gate input.
- "Mock runs of the wave 1 entries" in the plan's acceptance means dry runs (with `--mock` passed through, which no
  analysis reads today) on a planted root with synthetic songs. Running the real entries on the 24 R6-004 songs would
  compute outcomes on I-class inputs, which section 1.3 forbids (reversible lead decision).
- research.r7_runner_context is a Python test of the forwarding context (tests/r6/r7/test_runner_context.py), because
  it imports retained Python in-process (T4).
