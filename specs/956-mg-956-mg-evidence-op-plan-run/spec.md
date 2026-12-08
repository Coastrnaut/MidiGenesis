# Feature Specification: `mg_evidence op plan/run/studio/status`, the operator argv template table and secret-argument refusal (MG-956)

**Feature Branch**: `feat/mg-956-959-orchestration-3`

**Created**: 2026-12-08

**Status**: Draft

**Input**: Round 7 plan entry MG-956 (docs/lab/engineering/rounds/round7/round7-plan.md, group OC, Orchestration III):
port the studio.py operator's argv template table and `op plan`, `op run`, `op studio` and `op status` to the
repository's evidence tool, calling the studio programs through `--json`, with the secret-like argument refusal before
any call and the schema check of every step. Acceptance is research's docs/lab/paper/v2/equivalence-checklist.md
section 5: rows O4 (secret-argument refusal) and O9, inputs 5.1 (dev transcripts and planted copies), rule 5.3.

## Clarifications

### Session 2026-12-08

- Q: Does `mg_evidence op` wrap its output in the evidence tool's mg.evidence.cli/1 envelope when `--json` is given? → A: No. The `op` command takes its words unparsed and prints studio.py's mg.r6.operator/0 document in every case; `--json` reaches the verb as it does in studio.py (`op studio` drops it from the studio options, the other verbs refuse it as an unknown option, exit 2), so old and new stdout compare directly.
- Q: Which secret-like check runs for `op`: the evidence tool's general one (evidence.validation.secret_like) or studio.py's? → A: studio.py's: the `op` path runs before the tool's general check, refuses with `op.validation.secret_like`, the message "argument N looks like a credential; nothing was started and its value was not recorded" (N counted from the word `op` as index 0) and records the `rejected` record on an existing session; the patterns are the shared MG-908 ones.
- Q: What does a child record hold when the 900 s timeout ends a child? → A: exit null, and the stdout and stderr the launcher kept, which are empty (the shared launcher keeps no partial output, studio.py kept partial bytes). This is a declared difference under research condition 5, never reached on the test inputs, and listed in the equivalence notes.
- Q: Which Python interpreter starts the runner templates, and how is it recorded? → A: MG_EVIDENCE_PYTHON when set, else `python` found on PATH (as `mg_evidence run` and `run-all`); the argv records it as `{python}`, so the records do not depend on the interpreter path.
- Q: Where does the operator find the repository (`{repo}`: the runner, the operator guide, the skills, CMakePresets.json)? → A: The first folder at or above the evidence tool's own folder that holds scripts/experiments/studio.py; if none is found, the current folder. In-tree builds (build/<preset>/Release) always find the checkout they were built from.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan and run an entry through the operator without the Python wrapper (Priority: P1)

The experiment operator (a person or Claude Code following the r6-* skills and family runbooks) plans an experiment
entry with `mg_evidence op plan Exx --session NAME --dev-bin DIR`, then runs it with `mg_evidence op run --session
NAME`. Every child the operator starts (the runner dry run, the runner, the studio catalog and version calls) comes from
the one argv template table, exactly as `studio.py op plan` and `op run` start them, and the operator prints the same
mg.r6.operator/0 document with the same outcome (completed or step_unexpected_exit) and the same step.

**Why this priority**: the operator decides which children start with which arguments and what is recorded; a silent
change alters every recorded session (checklist section 5). The removal group cannot make studio.py a thin wrapper
(MG-963b) before the verbs exist in the executable.

**Independent Test**: on the MG-666 planted runner root (entry E93) and the development binaries, `op plan` and `op
run` are run once with studio.py and once with the evidence tool, each in its own session folder with the same session
name and pinned clock; the recorded argv of every child, the plan document and the printed outcome compare equal.

**Acceptance Scenarios**:

1. **Given** the planted root with entry E93 and a development binary folder, **When** `op plan E93` runs through both
   tools, **Then** the runner dry-run argv, the version argv, plan.json and the printed document are equal.
2. **Given** a planned session, **When** `op run` runs through both tools, **Then** the runner argv, the outcome and
   the step are equal; a run without a plan is refused with `op.refused.no_plan` (exit 7) by both.
3. **Given** a planned or run session, **When** `op status` runs, **Then** both tools print the same entry, record count,
   child count, has_plan and last outcome.

---

### User Story 2 - Call one studio command through the operator with a checked request (Priority: P1)

The operator runs one studio command with `mg_evidence op studio <words> [options] --session NAME --bin DIR`. Before
any process starts, the request is looked up in the studio catalog (the longest command-word prefix), positional words
are placed into parameters, every parameter is checked against the command's parameter schema, and `--expect` is
checked; only then the studio child starts with `--json`. The verdict is completed when the child's exit is expected,
else step_unexpected_exit at that record.

**Why this priority**: the request check is the schema check of every step; a request the old wrapper refused must be
refused with the same code, and one it accepted must start the same child.

**Independent Test**: on development sessions recorded against the studio host built in the tree, the same studio
requests (accepted, failing, unknown command, bad parameter type, missing required parameter, bad `--expect`) give the
same exit, code and outcome, and accepted requests record the same argv, through both tools.

**Acceptance Scenarios**:

1. **Given** a new session and the studio host, **When** `op studio info --input SONG` runs through both tools,
   **Then** the catalog, version and studio children have equal argv and the outcome is completed in both.
2. **Given** an unknown studio command, **When** it is requested, **Then** both tools exit 2 with
   `op.usage.unknown_request` and start no child.
3. **Given** a parameter that breaks the command's schema (type, enum, pattern, length, closed schema, required),
   **When** it is requested, **Then** both tools exit 5 with `op.validation.params` and the same field message.

---

### User Story 3 - Refuse a secret-like argument before anything starts (Priority: P1)

Any `op` request holding an argument that looks like a credential (key prefixes, bearer tokens, cloud access key ids,
the value after an option named key, token, password or secret, or a long mixed-case alphanumeric run that is not a
hex digest) is refused with exit 5 and `op.validation.secret_like` before any child starts, naming only the argument's
position. On an existing session a `rejected` record holds the verb, code and position, never the value.

**Why this priority**: row O4's secret-argument case; a credential must never reach a child or a record.

**Independent Test**: each planted secret shape is passed to each verb through both tools; the exit, code, message
(position) and the session's records compare equal, no child record is added, and the value appears in no output or
file.

**Acceptance Scenarios**:

1. **Given** an existing session, **When** `op studio info --note <key-shaped value>` is requested, **Then** both tools
   exit 5 with `op.validation.secret_like`, the same message naming argument position N, and append the same
   `rejected` record; no child starts.
2. **Given** no session, **When** a secret-like argument is passed to `op plan`, **Then** both tools refuse it the same
   way and create no session folder.

---

### User Story 4 - Keep the operator's command-line contract (Priority: P2)

Every path the runbooks and the r6-* skills call keeps the old arguments, exit codes and stdout/stderr contract (row
O9): one JSON document on stdout, `error: <message>` on stderr for a refusal, and only the R6-061 exit codes (0, 1, 2,
3, 5, 7).

**Why this priority**: the removal group turns studio.py into a thin wrapper over this command; the skills must not
notice.

**Independent Test**: one planted error case per exit code (usage, io, validation, refused, plus ok) gives the same
exit, code and stderr line through both tools.

**Acceptance Scenarios**:

1. **Given** an unknown verb, an unknown option, a missing value, a missing session, an invalid session name and an
   existing session for `op plan`, **When** each is requested, **Then** both tools give the same exit (2, 2, 2, 3, 5, 7)
   and code.

### Edge Cases

- `op` alone or a first word other than `op`: usage exit 2, `op.usage.verb`, verb null.
- An unknown template id never reaches a child: the table is closed; an unknown verb exits 2 (`op.usage.unknown_verb`).
- `op plan` without `--dev-bin`, with no or two entry ids: usage exit 2. `op run` with a positional word: usage exit 2.
- An invalid `--clock` value: validation exit 5 (`op.validation.clock`) before any session change or child start.
- `op studio` for a new session without `--bin`: usage exit 2; a binary folder without a studio program: io exit 3.
- A child that cannot start: io exit 3 (`op.io.no_binary`); a child that times out (900 s): exit null in the record,
  empty stdout and stderr (declared difference, see Clarifications), and the verdict names that step.
- `--json` anywhere in an `op` request: passed to the verb as in studio.py (no envelope).
- A failing child is never retried.
- Recorded argv, cwd and environment digests keep the anchors `{root}`, `{repo}`, `{sessions}`, `{scratch}`, `{bin}`,
  `{home}` and `{python}`: no home-directory path is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence op <verb> <args...>` MUST accept exactly the arguments of `studio.py op <verb>` for the verbs
  plan, run, studio and status (options anywhere, `--name value` pairs, the per-verb option table of studio.py), with
  its usage rules, codes and messages.
- **FR-002**: The operator MUST print one mg.r6.operator/0 document on stdout (`{"schema", "verb", "ok", "result" |
  "error": {code, message}}`, keys sorted, the same separators and escaping as studio.py's output) and `error:
  <message>` on stderr for a refusal, and exit only with the R6-061 codes (0 ok, 1 internal, 2 usage, 3 io, 5
  validation, 7 refused); a negative verdict is exit 0 with `result.outcome`.
- **FR-003**: Every child MUST come from the closed template table (catalog, version, studio, runner-dry-run, runner)
  with studio.py's placeholders and splicing, start as an argument list with no shell, in the session scratch folder,
  with the build tree's Qt bin folder first on PATH, a 900 s timeout and no retry.
- **FR-004**: `op plan Exx --dev-bin DIR [--clock T]` MUST run the runner dry run, read its steps from
  attempts.jsonl, record one version child per program the steps use, write plan.json (schema
  mg.r6.operator.plan/0) and create the session, with studio.py's outcome rules.
- **FR-005**: `op run [--bin-root DIR] [--clock T]` MUST refuse a session without a plan, run the runner with the
  development or `--bin-root` build arguments, and compare the run's calls with the plan's steps as studio.py does:
  a runner exit other than 0 gives step_unexpected_exit with step "runner"; otherwise the first step whose call is
  missing, extra or has an exit outside the plan's expected exits gives step_unexpected_exit with that step number
  (1-based); else completed. The result carries runner_exit and runner_outcome (the result.json outcome or null).
- **FR-006**: `op studio <words> [options] [--expect N]...` MUST look up the command in the studio catalog (longest
  word prefix), place positional words, check every parameter against the catalog parameter schema (type, enum,
  pattern, length, closed schema, required, the `--params` JSON object) and `--expect` before any child starts, then
  start the studio child with `--json`; a new session records the catalog and version children in its header.
- **FR-007**: `op status` MUST print the session, entry, record count, child count, has_plan and last outcome.
- **FR-008**: A secret-like argument (studio.py's patterns, research R3) MUST be refused with exit 5 and
  `op.validation.secret_like` before any child starts, with the message naming its position only; on an existing
  session a `rejected` record (verb, code, position) is appended and no argument value is kept anywhere.
- **FR-009**: Recorded values MUST keep the anchors of studio.py (no home-directory path); the Python interpreter of
  the runner templates is recorded as `{python}`.
- **FR-010**: The evidence tool MUST stay Qt-free and network-free (the mg_evidence link guard); children start only
  through the existing launch helpers.
- **FR-011** (research condition 10): every key the operator reads from another program's output MUST be classed
  required or optional with its emitter cited by file:line in the plan, and an optional key keeps studio.py's default
  exactly (absent means null); a required key that is missing gives studio.py's refusal (the catalog: `op.io.catalog`).
- **FR-012** (research condition 5): every raise on the ported paths MUST map to the same exit code and code.
- **FR-013**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): development binaries, the planted runner
  root, dev sessions recorded by the test against the studio host, and planted copies; never registered mode, the
  holdout, its backup or the sealed briefs. The comparison MUST be mechanical (`mg_evidence equiv` or a byte compare),
  only the fields declared in the path map as code identity may differ (rule 5.3), and the feature delivers the
  path-map rows and its equivalence notes.
- **FR-014**: studio.py MUST stay unchanged as the oracle (its thin wrapper is MG-963b).
- **FR-015**: The verdict test MUST print its OK line only on a passing outcome and include one planted failing case it
  expects to fail; tests that start the studio host MUST be registered only where that target exists.

### Key Entities

- **Template table**: template id to argv parts with placeholders (`{bin}/{program}`, `{words}`, `{options}`,
  `{entry}`, `{build}`, `{clock}`, `{python}`, `{scratch}`, `{root}`, `{repo}`).
- **Session**: `<sessions>/<name>/` with transcript.jsonl, session.json (local paths), plan.json, catalog.json,
  scratch/.
- **Operator document**: schema, verb, ok, result or error.
- **Plan**: schema, entry, runner_exit, runner_argv, steps [{step, program, config, argv, expected_exit}], binaries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every template used in the dev sessions (5 of 5 template ids), the recorded argv equals studio.py's.
- **SC-002**: 100% of the planted refusal cases (one per exit code and one per secret shape) give the same exit, code
  and message through both tools, and none starts a child.
- **SC-003**: The plan document of entry E93 is byte-identical between the two tools with a pinned clock.
- **SC-004**: `ctest -R "^(evidence\.r7_op_plan)$"` passes.

## Assumptions

- The operator's records are byte-identical to studio.py's, so the wrapper version string is unchanged and no field
  is declared as code identity (the path map lists none for MG-956).
- The interpreter for the runner templates is the environment variable MG_EVIDENCE_PYTHON, else `python` on PATH (as
  `mg_evidence run`); the repository root is found from the evidence tool's own folder.
- The transcript writer (hash chain, blobs, inputs) is MG-957; MG-956 uses it and is tested with it.
- Dependencies: MG-908 (transcript verify, secret patterns), MG-905, MG-930..934 (entries on main); OA's launch
  helper (mg_evidence_poll exec).
