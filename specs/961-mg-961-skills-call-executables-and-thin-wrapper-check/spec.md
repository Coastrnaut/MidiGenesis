# Feature Specification: Skills and runbooks call the executables, and the thin-wrapper check

**Feature Branch**: `feat/mg-960-965-equivalence-removal` (groups OD and R, MG-960..MG-965, one chain group)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-961 Skills and runbooks call the executables, and the thin-wrapper check (group OD,
Round 7). r6-run-experiment, r6-plan-experiment, r6-replay-verify, r6-new-experiment skills and the family runbooks
call mg_evidence and the studio programs instead of the Python orchestration; new governance.r7_thin_wrappers
(report-only until MG-965) and governance.r7_skills_executables; row O9."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-961 (group OD), section 2 ("Python that
remains") and conditions (b), (g). Acceptance source: research's docs/lab/paper/v2/equivalence-checklist.md section 1
(conditions 1-10), section 5 (inputs 5.1, row O9, record identity 5.3, no-peek 5.5); the operator contract
docs/lab/engineering/rounds/round6/operator/operator-contract.md; the op contracts of MG-956..MG-959 and the run
contracts of MG-950..MG-952.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An operator follows a skill and reaches the executables directly (Priority: P1)

A research operator types `/r6-plan-experiment E01`, `/r6-run-experiment E01`, `/r6-replay-verify <session>` or
`/r6-new-experiment <name>` in a Claude session. The skill and its family runbook tell the operator to run
`mg_evidence op ...` and `mg_evidence run ...` (and, where a runbook names one, a studio program) instead of
`python -I scripts/experiments/studio.py op ...` and `python -I scripts/experiments/run_experiment.py ...`. The plan
table, the outcomes and the reported hashes are the same as before.

**Why this priority**: the owner's amendment moves orchestration into the executables; while the skills still call the
Python, the Python cannot become a thin wrapper (MG-963, MG-964) without changing every operator path.

**Independent Test**: run each skill's command list in its dry path on one development entry, once with the skill text
of the previous revision (Python operator) and once with the new text (executables); compare plan, outcomes and
verdicts mechanically.

**Acceptance Scenarios**:

1. **Given** a development entry and a fresh session name, **When** the new r6-plan-experiment and r6-run-experiment
   command lists run in their dry path (`op plan` with `--dev-bin`, `op run` without `--bin-root`), **Then** the plan
   table, `plan_sha256`, the outcomes (`completed`, `verified`, `replayed`) and the runner result outcome equal those of
   the old command lists, apart from the declared 5.3 fields.
2. **Given** a recorded development session, **When** the new r6-replay-verify commands run, **Then** `op verify` gives
   the same outcome and chain head and `op replay` the same outcome and `first_mismatch` as the old commands.
3. **Given** a synthetic experiment name, **When** the new r6-new-experiment steps run (scaffold, freeze, run, verify,
   replay), **Then** each step's outcome and written files equal the old steps' on the same synthetic experiment.

---

### User Story 2 - The command contract of each operator path stays the same (row O9) (Priority: P1)

Research checks that every path the runbooks and skills call keeps its arguments, exit codes and stdout/stderr
contract, with one planted error case per exit code in the table.

**Why this priority**: row O9 is the acceptance of the thin-wrapper move; a changed exit code silently breaks the stop
rules of the skills.

**Independent Test**: for each command a skill or runbook names, run one planted case per listed exit code with the old
and the new command and compare exit code, error code and the stdout/stderr form.

**Acceptance Scenarios**:

1. **Given** the O9 table (command path x exit code), **When** each planted case runs old and new, **Then** exit code,
   error code and the output contract (JSON envelope on stdout, message on stderr) match for every row.
2. **Given** a skill names an exit code as expected (for example `op plan` exit 7 when the session exists), **When** the
   planted case runs, **Then** both paths give that code.

---

### User Story 3 - A check lists the logic still left in the Python wrappers (Priority: P1)

A maintainer runs `governance.r7_thin_wrappers` and sees, for every Python file under scripts/experiments outside the
retained set, the remaining logic sites (hashing, zip, schema validation, journal, transcript, rendering) with file
and line. Until MG-965 the check only reports; it always fails on its planted copy, a wrapper that computes a hash.

**Why this priority**: the removal group R needs a measurable target for "thin"; the plan names this check as the gate
MG-965 turns on.

**Independent Test**: run the check on the repository (it lists sites and passes in report mode) and on the planted
wrapper (it fails in enforce mode with the planted line named).

**Acceptance Scenarios**:

1. **Given** the repository, **When** the check runs in report mode, **Then** it prints every logic site as
   `site <file>:<line> <category>` and ends with `r7_thin_wrappers: OK (report-only, N sites)`.
2. **Given** a planted wrapper with a hash computation, **When** the self-test runs it in enforce mode, **Then** the
   check reports that line and fails; if the planted copy were not caught, the OK line is not printed.
3. **Given** a retained file (an eNN/analysis.py, theory_reference/, citations.py, stats.py while the parity oracle is
   needed, the studio client region of studio.py), **When** the check runs, **Then** it is not scanned and is listed as
   retained with its reason.

---

### Edge Cases

- A runbook command whose executable is not built: the skills check skips the studio and mg_evidence lines with a
  `skip:` line, as the existing skills check does without midigenesis_ws; the verb and option text is still checked
  against the committed op contract table.
- Exit code 1 (internal error) has no command-line path that reaches it on purpose: the O9 table lists it with that
  reason instead of a planted case (lead decision, for research to confirm at merge).
- A session recorded with the old skill files: its transcript header records the old skill sha256 values; `op verify`
  and `op replay` judge the recorded bytes and do not compare them with the current skill files, so old development
  transcripts still verify and replay.
- A new session records the new skill sha256 values in its transcript header: declared as a 5.3 code-identity field
  before merge.
- `MG_EVIDENCE_PYTHON` unset when a runner verb runs: `mg_evidence op` uses `python` on PATH (drift 2026-12-08: the variable is MG_EVIDENCE_PYTHON, not MG_OP_PYTHON); the tests set it.
- The r6-new-experiment run step: `mg_evidence run --entry docs/lab/experiments/<name>/prereg.md` (MG-951 prereg form);
  the experiment's own run.py keeps importing the studio client from studio.py (the client stays Python).
- A check finds a logic site inside a retained file (for example stats.py): not reported (retained), never exempted
  silently; retained files are a fixed list in the check with reasons.
- A wrapper parses JSON returned by an executable to pass on its exit code: allowed (argument parsing and calling);
  writing a JSON file, hashing or validating a schema is a logic site.

## Clarifications

### Session 2026-12-07

- Q: Do the skills call `mg_evidence` directly or through studio.py? -> A: Directly: fenced command lines become
  `<evidence>/mg_evidence op <verb> ...` and `<evidence>/mg_evidence run ...`, with `<evidence>`
  the folder of the built mg_evidence; studio.py's own operator becomes a forwarder only in MG-963 (reversible lead
  decision; matches "call mg_evidence and the studio programs instead of the Python orchestration").
- Q: How does the existing skills check (`governance.r6_operator_skills_commands`) treat the new lines? -> A: It keeps
  its name, labels and pass condition (T2) and learns the new form: `mg_evidence op <verb>` and `mg_evidence run` lines
  are checked against the op and run option tables (from `mg_evidence --help --json` when mg_evidence is built, else a
  skip line); a remaining `scripts/experiments/studio.py op` or `run_experiment.py` line in a skill is a finding; its
  three planted cases keep their meaning in the new form.
- Q: Which files are retained (not scanned) by `governance.r7_thin_wrappers`? -> A: scripts/experiments/eNN/*.py (the
  per-entry analysis scripts), scripts/experiments/theory_reference/, citations.py, stats.py (until
  `governance.r6_stats_parity` covers every method), the studio client region of studio.py (from the `client (MG-752)`
  section marker through `# END generated studio api`), and the residual-Python items research named (for example
  corpus.py `load_stored` for E48, MG-940 W5), each listed in a committed exemption file with its reason.
- Q: What counts as a logic site? -> A: Any of: `hashlib` or a sha256 call; `zipfile`; JSON schema validation; journal
  or transcript writes (hash chains, jsonl appends); rendering of result.md, deviations.md, README or tables; canonical
  JSON writing to files; holdout or freeze checks. Argument parsing, building an argv, starting an executable, reading
  its exit code and its JSON envelope, and printing what it returned are not.
- Q: Where does the skills dry-path test run? -> A: `governance.r7_skills_executables`, registered only where
  midigenesis_ws and mg_evidence targets exist, on development entry E01 and a synthetic experiment in the test's work
  folder, never `--bin-root`, with a fixed `--clock`; it compares old (previous revision's skill text run against
  studio.py) and new (current skill text against mg_evidence) with `mg_evidence equiv` where files are compared.
- Q: How is `governance.r7_thin_wrappers` built and how does report-only turn into enforce? -> A: A cmake -P script
  (tests/governance/r7/thin_wrappers_test.cmake) that scans lines with fixed regular expressions per category; the
  CTest passes `-DMODE=report`; MG-965 changes the registration to `-DMODE=enforce` in the same commit that removes the
  last site. The self-test always runs its planted wrapper with MODE=enforce (reversible lead decision: CMake tooling,
  no compiled code for a line scan).
- Q: Which revision is the old side of the skills comparison? -> A: The command lines of the skill and runbook text
  at the last commit before MG-961 rewrites the skills, captured once into a committed fixture
  (tests/r6/operator/skills/old_commands.txt, with that revision and the sha256 of each source file in its header) and
  run against studio.py of the same checkout, which stays the operator oracle until MG-963. (`mg_evidence equiv export`
  exports only scripts/experiments, so it is not used for skill text; analyze finding U1.)
- Q: What are the run limits of `governance.r7_skills_executables`? -> A: TIMEOUT 900, its own work folder under the
  build tree (no RUN_SERIAL needed), one development entry (E01) and one synthetic experiment, fixed `--clock
  2026-01-01T00:00:00Z`, `MG_EVIDENCE_PYTHON` set to the configured Python (drift 2026-12-08).

### Drift against main 20f04eb27 (2026-12-08, reversible lead decisions)

- The interpreter variable of `mg_evidence op` is `MG_EVIDENCE_PYTHON` (tools/evidence/op_session.cpp:137), default
  `python` on PATH; there is no `MG_OP_PYTHON`. Skill lines are `<evidence>/mg_evidence op <verb> ...` with no prefix;
  the tests set `MG_EVIDENCE_PYTHON` to the configured Python.
- `mg_evidence --help --json` lists `op` as one raw command (`<verb> [arguments...]`) without per-verb options, so the
  embedded skills check keeps studio.py's VERBS and VERB_OPTIONS as the option oracle for `mg_evidence op` lines (the
  tables MG-956 ported, proven equal by evidence.r7_op_plan's unknown-option and missing-value cases) until MG-963, and
  takes the `run` options from `mg_evidence --help --json`'s run usage (entry, bin, root, python for the prereg form).
- One E01 dry run takes about 4.5 minutes on the slot, so the old and new dry paths (plan, run, replay, twice) do not fit
  TIMEOUT 900. The dry paths run on the planted runner root's development entry E93 (tests/r6/runner/plant.py, P class,
  the root evidence.r7_op_plan uses); E01 stays the entry the skills name in their examples.
- The skill lines carry no `--sessions`, `--root` or `--clock`; the test appends `--sessions` and `--root` (its work
  folder, never the repository's out/) to every op line and `--clock 2026-01-01T00:00:00Z` to plan and run, and passes
  `--root` to the prereg run.
- r6-new-experiment had its step commands inline (not in a fenced block); the rewrite puts steps 1, 5, 6 and 7 in one
  fenced `sh` block so the commands check and the dry path read them; the old side is the inline studio.py and
  run_experiment.py form captured in old_commands.txt.
- O9 exit-code table corrected from the code (studio.py raise sites, run_experiment.py entry_main): op plan, op
  new-experiment and the prereg run have no path to exit 3; op status, verify and report have no path to exit 7;
  op plan's 7 is session exists, op replay's 7 a non-empty `--fresh` folder (op.replay.fresh_not_empty).
- corpus.py has no `load_stored` at this revision (E48's reader sits with the retained e[0-9][0-9] analysis), so that
  retained region is not listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The four skills (.claude/skills/r6-run-experiment, r6-plan-experiment, r6-replay-verify,
  r6-new-experiment) and the seven family runbooks MUST name only `mg_evidence op`, `mg_evidence run` and studio
  programs in their command blocks; no command line may start `python -I scripts/experiments/studio.py op` or
  `python -I scripts/experiments/run_experiment.py`. The client usage in r6-new-experiment (`from studio import Client,
  StudioError, api`) stays, because the client is retained Python.
- **FR-002**: The skills' stop rules, expected exits and report fields MUST keep their meaning: every exit code and
  outcome a skill or runbook names MUST be the one the executable returns on that path (MG-956..MG-959 and MG-951
  contracts), and the runbook sha256 table in r6-run-experiment MUST be updated so `governance.r6_operator_skills_lint`
  passes.
- **FR-003**: The dry path of each skill MUST give the same plan table, `plan_sha256`, outcomes, chain head, replay
  outcome, `first_mismatch` and runner result outcome as the previous skill text on development entry E01 and on one
  synthetic experiment; only declared 5.3 fields may differ.
- **FR-004 (row O9)**: For every command path the skills and runbooks call, the O9 table MUST list each exit code the
  path can return (0, 2, 3, 5, 7; 1 listed with its reason), and one planted case per listed code MUST give the same
  exit code, error code and stdout/stderr form old and new.
- **FR-005 (5.3)**: The transcript header's skill sha256 values for new sessions MUST be declared as a code-identity
  field in the path-map proposal before merge; no other field may differ.
- **FR-006**: `governance.r7_thin_wrappers` MUST scan every `.py` file under scripts/experiments except the retained
  set (Clarifications), report each logic site as `site <file>:<line> <category>`, list each retained file with its
  reason, and end with `r7_thin_wrappers: OK (report-only, N sites)` in report mode (`-DMODE=report`); enforce mode
  (`-DMODE=enforce`, switched on by MG-965) MUST print `FAIL ` per site and fail when N > 0, and print
  `r7_thin_wrappers: OK (enforce, 0 sites)` otherwise.
- **FR-007 (OK-line rule)**: The check's self-test MUST run a planted wrapper with a hash computation in enforce mode
  and require a failure naming that line; the OK line is printed only when the repository scan completed and every
  planted case failed as expected. It is registered with PASS_REGULAR_EXPRESSION on the OK line and
  FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `.
- **FR-008**: `governance.r7_skills_executables` MUST run the dry paths of FR-003 and the O9 cases of FR-004, print
  `r7_skills_executables: OK` only when every comparison is identical (or a declared 5.3 field) and every planted
  failing case failed, and use FAIL_REGULAR_EXPRESSION; it MUST include one planted case whose verdict must fail (a
  skill line with an unknown op verb, which the old and new paths both refuse with exit 2).
- **FR-009 (condition 10)**: Every key the skills test or the checks read from executable output (envelope `result`,
  `error.code`, `plan_sha256`, chain head, `first_mismatch`, outcome) MUST be classed required or optional from the
  emitting code with a file:line citation (the mg_evidence op/run source once merged, studio.py for the old side);
  optional keys keep the old default exactly; a missing required key fails with exit 5 naming the key and the file; the
  equivalence log lists every old silent default of the replaced skill paths. In a run of record a missing required
  key means fix and rerun, never exclusion.
- **FR-010 (condition 5)**: Each OpError raise of studio.py on a path the skills call MUST map to the same exit code
  and error code from mg_evidence (refusal, usage or technical failure); the O9 table names the mapping.
- **FR-011 (inputs)**: All comparisons MUST use only development entry runs in dry or mock mode, development
  transcripts and planted copies, and synthetic experiments; never `--bin-root`, registered inputs, the holdout, its
  backup or the sealed briefs; nothing under out/ is walked.
- **FR-012 (registration)**: The change MUST leave frozen.json, its pinned files (claim-table rules, multiplicity
  registry, entry texts) and the deviation-log registration rows byte-unchanged; it edits no Python under
  scripts/experiments.
- **FR-013 (build split)**: `governance.r7_thin_wrappers` MUST need no build target, no Python and no network;
  `governance.r7_skills_executables` is registered only where midigenesis_ws and mg_evidence targets exist, and
  mg_evidence stays Qt-free with no network.
- **FR-014**: The feature MUST deliver its equivalence log (row O9 part) and path-map rows (the skill command lines,
  old to new) into the orchestration section of MG-960.

### Key Entities

- **Skill command line**: skill or runbook file, old form, new form, placeholders.
- **O9 row**: command path, exit code, planted case, old exit and error code, new exit and error code, output form,
  match.
- **Logic site**: file, line, category.
- **Retained file**: path or region, reason, end condition (for example stats.py until parity covers every method).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 command lines in the four skills and seven runbooks call studio.py's operator or run_experiment.py.
- **SC-002**: 4 of 4 skills give the same plan, outcomes and verdicts on their dry path as before.
- **SC-003**: Every command path the skills call has one planted case per listed exit code, and 100% match old and
  new.
- **SC-004**: The thin-wrapper check lists 100% of logic sites outside the retained set and fails on 1 of 1 planted
  wrapper; it never prints its OK line when the planted case passes.
- **SC-005**: 0 bytes change in frozen.json, its pinned files and the deviation-log registration rows.

## Assumptions

- MG-956..MG-959 (op), MG-950..MG-952 (run-all, run) are merged before implement; their contracts are read from their
  branches until then. MG-960 is a predecessor for the orchestration section.
- The family runbooks are research-facing documentation owned by engineering (MG-810); changing their commands does
  not change any registered entry.
- The existing skills checks (`governance.r6_operator_skills_lint|commands|cover`) stay Python-embedded cmake drivers
  until a harness group converts them; this feature only teaches them the new command form.
- The old side of every comparison is the previous revision's skill text run against studio.py, which stays the oracle
  until MG-963.
