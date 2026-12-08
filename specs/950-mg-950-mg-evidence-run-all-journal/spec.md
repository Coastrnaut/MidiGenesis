# Feature Specification: `mg_evidence run-all` with its stage journal and `--resume` (MG-950)

**Feature Branch**: `feat/mg-950-952-orchestration-1`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-950 (docs/lab/engineering/rounds/round7/round7-plan.md, group OA, Orchestration I):
port the evidence.py run-all driver (dependency order and reuse keys from the registry, one stage journal per run
with `--resume`, each entry run through `mg_evidence run` of MG-951) to the repository's evidence tool. Acceptance is
research's docs/lab/paper/v2/equivalence-checklist.md section 5: rows O1 and O2, inputs 5.1, record identity 5.3.

## Clarifications

### Session 2026-12-07

- Q: Does run-all start each entry runner as a separate process or call it inside its own process? → A: A separate child process of the same evidence tool (`mg_evidence run --entry Exx ...`), as evidence.py starts run_experiment.py, so a crash or kill of one entry cannot corrupt the driver and the kill-point census sees the same process tree.
- Q: Which Python interpreter does run-all hand to the entry runner for the analysis step? → A: `--python EXE` when given, else the environment variable MG_EVIDENCE_PYTHON, else `python` found on PATH; the interpreter path is never written into a run file (only its use is implied by the runner), so it is not a record field.
- Q: What does run-all print without `--json`? → A: evidence.py's document byte for byte (two-space indented, sorted keys, final newline), so the old and new stdout compare directly; `--json` wraps the same document in the mg.evidence.cli/1 envelope.
- Q: How is a run killed and resumed on Linux, where there is no taskkill? → A: The kill-point census kills the whole process group (Linux) or the process tree (Windows, taskkill /F /T); the resume rules are the same on both platforms, and runs of record stay Windows-only.
- Q: Does a missing required runner key stop the whole run-all or only that entry? → A: Only that entry becomes a technical-failure record (status failed, reason `missing_key: <key> in E-NN/<file>`); the other entries still run, the summary is written, and the command then exits 5 so a run of record is fixed and rerun, never treated as an exclusion.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run every registered entry with one command (Priority: P1)

The evidence operator (the lead at the freeze, later the evidence.py thin wrapper of MG-964 and the clean room of
MG-953) runs every registered experiment entry with one command. The tool orders the entries by their dependencies
(ties by entry number), decides per entry run, reuse, not_run, blocked or entry_hash_mismatch exactly as evidence.py
does, runs each `run` entry through the evidence tool's entry runner, and writes plan.json, summary.json,
selfcheck.json, run.log, journal.jsonl and the bundle into one run folder. The verdict is in the summary's outcome
(complete, run_failed, entry_hash_mismatch, selfcheck_failed).

**Why this priority**: run-all decides which entries run, in what order and with which inputs, so a silent change
alters every entry (checklist section 5). Nothing else in the orchestration groups can leave Python before it.

**Independent Test**: on a planted root whose synthetic registry copies every one of the 42 registry rows with
stand-in analyses (synthetic and planted inputs only), the old run-all (evidence.py) and the new one (the evidence
tool) are run with the same arguments and fixed clock; the plan, the stage sequence and each entry's status compare
identical under the comparator of MG-907.

**Acceptance Scenarios**:

1. **Given** the repository's registry and entries file, **When** run-all is asked for the plan only (`--dry-run`),
   **Then** the dependency order, every decision and every reuse key equal evidence.py's for all 42 entries (row O1).
2. **Given** the planted pipeline root (MG-786 entries E81..E87) and development binaries, **When** run-all runs, **Then** the stage sequence
   (plan, each entry, summary, bundle) and the per-entry status (ran, reused, not_run, failed, blocked_by,
   entry_hash_mismatch) equal evidence.py's, and the journal records are byte-identical after removing only the
   declared volatile and code-identity fields (row O2, rule 5.3).
3. **Given** a planted technical failure in one entry, **When** run-all runs, **Then** that entry has status failed
   with evidence.py's reason, the other entries still run, and the outcome is run_failed, as in evidence.py.
4. **Given** a planted entry whose predecessor fails, **When** run-all runs, **Then** the dependent entry is
   blocked_by the predecessor with evidence.py's reason text.

---

### User Story 2 - Resume a killed run without running a stage twice (Priority: P1)

A run that was killed (power loss, a stopped gate, a crash) is resumed with `--resume RUN-DIR`. The tool reads the
checksummed journal, reuses the verified prefix of completed stages, removes leftover temporary files and the folder
of an interrupted entry, re-runs the rest, and writes resume.json. A damaged record before the last one gives the
outcome stale_journal; a torn last record is ignored and listed as a deviation.

**Why this priority**: the freeze runs take hours; a kill must cost only the interrupted stage, and the resume must
never run a completed stage twice nor accept a damaged record (row O2 planted cases).

**Independent Test**: the kill-point census kills the run's process tree after each journal stage and each atomic
write, then resumes; the final outputs (bundle content root) equal an uninterrupted run and no stage runs twice, for
the old and the new tool alike.

**Acceptance Scenarios**:

1. **Given** a run killed at kill point N (each `start:`, `done:`, `atomic:` and `bundle:` point in turn), **When** it
   is resumed, **Then** the bundle content root equals the uninterrupted run's and every stage with a completion
   record is reused, not re-run.
2. **Given** a journal whose last record is torn (no line end, or a bad checksum on the last line), **When** it is
   resumed, **Then** the record is dropped, resume.json lists the deviation, and that stage re-runs.
3. **Given** a journal with a damaged record before the last one, **When** it is resumed, **Then** the outcome is
   stale_journal with evidence.py's reason text and nothing runs.
4. **Given** an entry folder holding a file the journal does not list, **When** it is resumed, **Then** the prefix ends
   at that entry with reason `unlisted file: <path>` and the entry re-runs.

---

### User Story 3 - Show equivalence before the Python driver is retired (Priority: P2)

Research checks at merge that the new run-all gives the same records as evidence.py on allowed inputs only: the
equivalence log, the path-map rows (old path, new command, commit, test names) with the code-identity fields declared
before merge, and the orchestration section of the equivalence report.

**Why this priority**: evidence.py stays the oracle until the removal group makes it a thin wrapper (MG-964); without
the log the group is returned before merge.

**Independent Test**: the equivalence log lists each comparison with its input class (D, S or P), the per-field
verdict and the planted cases; a run that names a registered input or the holdout is refused by the test harness.

**Acceptance Scenarios**:

1. **Given** the equivalence run, **When** the comparator reports, **Then** every compared field is identical or a
   declared 5.3 field, and the log names the inputs and their classes.
2. **Given** a planted extra difference outside the declared fields, **When** the comparator runs, **Then** it reports
   it as different (the check catches it).

### Edge Cases

- `--resume` with `--out`, `--dry-run` or `--rerun-all`: usage exit 2 (evidence.py text).
- `--jobs` outside 1..4: usage exit 2; `--bin-root` with `--dev-bin`: usage exit 2; neither (without `--dry-run`):
  usage exit 2.
- `--only Exx` names no registered entry: usage exit 2; `--only` keeps the entry and its transitive predecessors.
- The output folder exists and is not empty: io exit 3; `--resume` folder without journal.jsonl: io exit 3.
- A malformed registry or a dependency cycle: validation exit 5 naming the entries.
- The registry check finds problems (selfcheck_failed): the summary is printed with entries_run 0, exit 0.
- A failed preflight check other than a changed entry text stops every entry (status not_run, reason "preflight
  failed (selfcheck.json)"); a changed entry text alone keeps MG-786's verdict (that entry entry_hash_mismatch).
- No evidence-build record (MG-769 pending): nothing is reused; the reason says so.
- An entry runner that times out (7200 s) gives status failed "runner timeout"; an entry runner that cannot start
  (missing executable) gives status failed with reason `runner start failed: <detail>` (declared difference: the old
  driver raised an unhandled OSError, condition 5).
- An entry result.json present but missing a required key: the entry is a technical failure naming the key and file
  (condition 10); run-all exits 5 after writing the summary.
- Paths in every output are repository-relative or folder names only; no home-directory path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence run-all [--out DIR] [--dry-run] [--only Exx] [--rerun-all] [--jobs N] [--bin-root DIR |
  --dev-bin DIR] [--root DIR] [--registry FILE] [--clock T] [--python EXE]` and `mg_evidence run-all --resume RUN-DIR
  (--bin-root DIR | --dev-bin DIR)` MUST accept evidence.py run-all's options with its usage rules and texts, plus
  `--python` (the interpreter the entry runner gives the analysis step) and the test-only `--test-pause-file`,
  `--test-pause-at`, `--test-no-verify` and `--test-probe-cmd` (the selfcheck probe command), inert unless given.
- **FR-002**: The plan MUST order the registry entries by Kahn's algorithm with the ready set sorted by entry number,
  restrict to `--only` and its transitive predecessors, and decide per entry entry_hash_mismatch, not_run (cost class),
  blocked, reuse or run with evidence.py's reasons, reading reuse keys through the registry commands of MG-908 and the
  evidence-build record through MG-916; `--dry-run` prints the plan (schema midigenesis.r6.evidence_plan.v1) and
  runs nothing.
- **FR-003**: run-all MUST run the self-check preflight (MG-908) before any entry and its postflight before the
  summary, with evidence.py's blocking rule, and write selfcheck.json and selfcheck-probe.json.
- **FR-004**: Each `run` entry MUST run as a separate child process of `mg_evidence run --entry Exx --root ROOT --out
  RUN/E-NN <bins> [--clock T] [--python EXE]` (MG-951), at most `--jobs` independent entries per wave, with its
  stdout and stderr in RUN/E-NN/runner.log in evidence.py's layout, and a 7200 s timeout. The interpreter is
  `--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH, and is never written into a run file.
- **FR-005**: The per-entry status record MUST equal evidence.py summarize_status (id, runner_exit, result_outcome,
  reason, status ran|failed, manifest_sha256, folder, songs, rerun_because) and the summary MUST equal evidence.py's
  (schema midigenesis.r6.evidence_summary.v1, counts by status, outcome rule complete / run_failed /
  entry_hash_mismatch / selfcheck_failed, `failure` through blocked chains).
- **FR-006**: The journal MUST be journal.jsonl with one canonical, checksummed record per stage start and completion
  (seq, event, stage, inputs_sha256, outputs, status, checksum) in evidence.py's byte layout; stage inputs MUST be
  the sha256 of {stage, base, upstream} as evidence.py computes them; every file the tool writes itself MUST be written
  atomically (temporary file, flush, replace).
- **FR-007**: `--resume` MUST read the journal, accept the verified prefix (completion record present, inputs equal,
  outputs present with equal sha256, no unlisted file in an entry folder unless `--test-no-verify`), drop a torn last
  record with a deviation, report stale_journal for a damaged earlier record, remove leftover temporary files and the
  folder of each re-run entry, and write resume.json (schema midigenesis.r6.resume.v1) as evidence.py does.
- **FR-008**: The test kill-point hook MUST count and label points exactly as evidence.py (`start:<stage>`,
  `done:<stage>`, `atomic:<file>`, `bundle:<...>`), append them to the pause file and stop at `--test-pause-at` so the
  same kill-point census applies to both tools.
- **FR-009**: The bundle stage MUST write bundle.zip and bundle-manifest.json through the bundle writer of MG-910 so
  the content root equals evidence.py's for the same run folder.
- **FR-010**: Exit codes MUST be 0 when the command did its job (verdict in outcome, including stale_journal and
  selfcheck_failed), 2 usage, 3 io, 5 validation (malformed registry, dependency cycle, or a missing required runner
  key, FR-011); output MUST be canonical JSON in the mg.evidence.cli/1 envelope with its schema under docs/cli/schema/
  when `--json` is given and evidence.py's document otherwise.
- **FR-011** (research condition 10): every key run-all reads from another program's output MUST be classed required
  or optional from its emitter with a src or tools file:line citation in the contract. run-all reads no studio key
  itself (the preflight's `--version --json` keys are classed in MG-908's census). From the entry runner it reads
  result.json `outcome` (required) and `reason` (optional), and manifest.json `songs` (required). An optional key keeps
  evidence.py's default exactly (absent means null). A missing required key MUST give that entry a technical-failure
  record (status failed, reason `missing_key: <key> in E-NN/<file>`) while the other entries still run, and exit 5 after the summary is written. In a run of record
  this means fix and rerun, never an exclusion. The equivalence report lists every old silent default as required or
  optional.
- **FR-012** (research condition 5): every raise of evidence.py's run-all path MUST map to a matching outcome in the
  new tool: Fail(code, text) to the same exit code and diagnostic, a runner timeout to status failed "runner timeout",
  and the unhandled start error to status failed "runner start failed: <detail>" (declared difference).
- **FR-013**: The tool MUST stay Qt-free and network-free (the mg_evidence link guard), start child processes and git
  only through the existing process helper, and write repository-relative paths or folder names only.
- **FR-014**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): `--dry-run` plans on the repository's
  registry, development (`--dev-bin`) runs on planted roots with synthetic entries and stand-in analyses, and planted
  copies of their journals; never registered mode, the holdout, its backup or the sealed briefs. The comparison MUST
  be mechanical (`mg_evidence equiv`, MG-907). Only the volatile fields (clock time, duration, process id, host) and the
  code-identity fields declared in the path map before merge may differ, including their effect on a hash that covers
  them. The feature delivers the path-map rows, specs/950-mg-950-mg-evidence-run-all-journal/equivalence.md and the
  orchestration section of the equivalence report.
- **FR-015**: Verdict tests MUST print their OK line only on an ok outcome (or use FAIL_REGULAR_EXPRESSION), and each
  verdict test MUST include one planted failing-verdict case that it expects to fail. Tests that start the studio CLI
  (midigenesis_ws) MUST be registered only where that target exists, because the Qt-free core build lacks it.
- **FR-016**: evidence.py MUST stay unchanged as the oracle (its thin wrapper is MG-964); the existing CTests
  governance.r6_journal_resume and governance.r6_journal_kill_points MUST keep their names, labels, RUN_SERIAL,
  timeouts and pass expressions and gain a pass over the new tool.

### Key Entities

- **Plan**: registry entry count, order, only, rerun_all, entries [{id, depends_on, cost, decision, reason, reuse,
  blocked_by}].
- **Journal record**: seq, event start|done, stage (plan, Exx, summary, bundle), inputs_sha256, outputs {path: sha256},
  status (entry status record), checksum.
- **Resume record**: records, torn, reused, rerun, first_rerun, removed, verify, deviations.
- **Entry status**: id, status, runner_exit, result_outcome, reason, manifest_sha256, folder, songs, blocked_by,
  rerun_because, reuse.
- **Summary**: run_id, out, outcome, mode, only, rerun_all, registry_sha256, plan_sha256, selfcheck, counts, entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all 42 registry entries, the planned order, decisions and reuse keys equal the old driver's (42 of
  42 identical).
- **SC-002**: On the planted pipeline root (MG-786 entries E81..E87, plus a stale registry hash) the stage sequence and every entry status are identical old vs new, and
  journal records differ only in declared fields (0 undeclared differences).
- **SC-003**: Every kill point of the census (each start, done, atomic and bundle point) followed by a resume gives the
  uninterrupted content root, with 0 stages re-run after their completion record, for both tools.
- **SC-004**: The planted cases (a technical failure in one entry, a missing predecessor, a torn last record, a damaged
  earlier record, an unlisted file, a missing required runner key) each give the same verdict and record old and new
  (the last one a declared rule-driven difference), 6 of 6.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_run_all|governance\.r6_journal_resume|governance\.r6_journal_kill_points)$"`
  passes (3 of 3).

## Assumptions

- The entry runner `mg_evidence run` (MG-951, rendering MG-952) and the bundle writer (MG-910, group G2) are on main
  before this feature implements; MG-910 is not in the plan's predecessor list and is added as a dependency note
  (reversible lead decision, applied in the daily amendment window).
- The planted root is the MG-786/789 pipeline plant (tests/r6/pipeline/orchestrator, entries E81..E87: two censuses,
  one after both, a failing analysis and the entry after it, a paid and a live-model entry), which reaches every
  status and decision (ran, failed, blocked_by, not_run, entry_hash_mismatch with a stale registry hash, reused on
  resume); the 42 registry entries are covered by the `--dry-run` plan comparison (reversible lead decision at
  implement, replacing one synthetic row per registry entry). Its analyses are stand-ins that call no provider.
- "Mock run of every entry" in the plan's acceptance means that planted root run in development mode, plus the
  repository's 42 entries planned with `--dry-run`, because evidence.py run-all has no mock flag (reversible lead
  decision).
- Runs use a fixed `--clock`, so manifests carry no wall-clock time.
