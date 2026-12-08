# Research: MG-950 `mg_evidence run-all`

## R1. How each entry runs
- Decision: a child process `mg_evidence run --entry Exx --root ROOT --out RUN/E-NN <bins> [--clock T] [--python EXE]`.
  Its stdout and stderr go into runner.log as `stdout + "\n--- stderr ---\n" + stderr`, with a 7200 s timeout.
- Rationale: this is the same isolation and log layout as evidence.py's `run_entry` (scripts/experiments/evidence.py:385-398).
- Alternatives: in-process call (rejected: crash coupling, census differs); keep calling run_experiment.py (rejected:
  that is the oracle, and MG-964 makes evidence.py a wrapper over this tool).

## R2. Parallel waves
- Decision: a wave is the ready entries, limited to `--jobs` (1..4). All entries in a wave start before the first is
  awaited, and their results are recorded in wave order, as in evidence.py:900-950. Threads are std::thread over the
  proc helper.
- Rationale: the journal record order must equal evidence.py's (start records first, then done records in launch
  order).

## R3. Kill points
- Decision: `point(label)` counts calls and appends `N label` to the pause file. When N equals `--test-pause-at` it
  appends `PAUSED N label` and sleeps 900 s. Labels are those of evidence.py: `start:<stage>`, `done:<stage>`,
  `atomic:<file>`, and `bundle:mid` (evidence.py:541, inside the bundle writer). The MG-910 bundle writer has no
  such point (checked on feat/mg-910-912-evidence-pack), so MG-950 adds an optional kill-point callback to it, inert by
  default, that fires `bundle:mid` at evidence.py's position (analyze finding A1).
- Rationale: the existing census (tests/r6/pipeline/resume/test_journal_kill_points.py) is reused unchanged, with a
  tool switch.

## R4. Volatile and code-identity fields (rule 5.3)
- Decision: run.log timestamps are volatile. RUNNER_VERSION stays r6-runner/1.0.0. runner.log stderr is the only
  candidate code-identity field, declared in the path map before merge if it differs.
- Rationale: RUNNER_VERSION is in REUSE_KEY (evidence.py:166) and in frozen.json (freeze.py:43,278). Changing it would
  make every committed result non-reusable, a behavioural change.

## R5. Equivalence inputs
- Decision:
  - O1: the repository's registry, planned with `--dry-run` (reading the registry is allowed by 5.1).
  - O2: a planted root that mirrors the 42 ids and dependencies (E26 "*", E39 contrast, E63 after E57) with synthetic
    entry texts and stand-in analyses giving support, null, not_estimable and not_run, plus one planted failure and
    one planted missing predecessor.
  - Never registered mode, the holdout, its backup or the sealed briefs.
- Rationale: evidence.py run-all has no mock flag. A full development run of the real entries would take hours and
  touch R6-004 songs (I inputs), where outcomes may not be computed.

## R6. Missing required keys (condition 10)
- Decision: a result.json without `outcome` or a manifest.json without `songs` gives that entry status failed with
  reason `missing_key: <key> in E-NN/<file>`. The run continues, the summary is written, and the command exits 5.
- Rationale: condition 10 requires exit 5 naming the key and the file, and stopping the other entries would lose work
  in a multi-hour run. The difference from evidence.py shows only on planted missing-key inputs.

## R7. Python interpreter
- Decision: `--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH. The CTests pass ${Python3_EXECUTABLE}.
- Rationale: the analysis step stays Python (MG-951). The interpreter must be explicit in tests and never recorded.
