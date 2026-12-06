# Feature Specification: Operator wrapper: convenience entry point for recorded runs

**Feature Branch**: `feat/mg-683-729-journeys-fingerprints` (group branch; spec directory `specs/729-mg-729-operator-wrapper-convenience-entry-point-for-rec`)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-729 (R6-182) Operator wrapper: convenience entry point for recorded runs. Why: theme T30 (Claude Code sessions as experiment operators); informs paper reasons C20-R4, C20-R2, C12-R3 (moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: the operating agent has one small, documented interface whose every action is recorded (C20-R4), drives the product through the studio CLI (C20-R2), and keeps at-most-once behaviour (C12-R3). Basis: Yang et al. 2024, arXiv:2405.15793 (a small agent-computer interface with informative feedback); Saltzer and Schroeder 1975, doi:10.1109/PROC.1975.9939 (economy of mechanism). Failure that must be detectable: a started child is missing from the transcript, a schema-invalid request starts a process, or a failed step is retried."

**Ledger scope**: `python -I scripts/experiments/studio.py op` with verbs `plan`, `run`, `status`, `replay`, `verify` and `report`; every child gets the Qt bin folder prepended to PATH (preamble P5); `plan` prints the R6-002 runner's dry-run command list for the entry (`run_experiment.py --dry-run`) with argv, expected exit codes and pinned binaries per step and stores its sha256 in the transcript header; JSON on stdout, diagnostics on stderr; only the R6-061 exit codes (0 ok including negative verdicts in `result.outcome`: `step_unexpected_exit`, `replay_mismatch`, `chain_broken`; 2 usage; 3 io; 5 validation with the field named; 7 refused/stale, replay on another build without `--cross-build`; 1 internal error); runs the R6-002 runner, the agent-free pipeline script (once it exists) and `midigenesis_ws studio` commands from a table of argv templates; arguments checked against the catalog schema; argv list (no shell), pinned binaries, offline defaults, session scratch as working directory; at most 4 children at once; never retries, never resends. Acceptance: each verb runs on fixtures with its documented R6-061 exit code and op declares no code outside that table (`governance.r6_operator_exit_codes`); an unknown request exits 2 and a schema-invalid argument exits 5, each with the field named and no process started; a failing step ends the run with exit 0 and `result.outcome: step_unexpected_exit` naming the step, not retried; every started child appears in the transcript with its template id; the smoke test drives `midigenesis_ws studio info` and the R6-002 runner self-test through the wrapper; `ctest --preset windows-msvc-release -R "^(governance\.r6_operator_wrapper_table|governance\.r6_operator_wrapper_schema|governance\.r6_operator_exit_codes|cli\.r6_operator_wrapper_smoke)"` passes. Predecessors: MG-693 (operator guide), MG-666 (runner), MG-662 (studio CLI core), MG-684 (catalog), MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Why a wrapper at all? → A: One recording point is easy to check and to replay; it is for convenience and evidence, not to stop the session doing anything. No safety guard is used (owner decision 2026-12-03): no hook, settings entry, marker file or command-refusing profile is installed, and the session works under the desktop app's ordinary permission prompts.
- Q: Windows process start? → A: subprocess with an argv list, CREATE_NO_WINDOW, below-normal priority as the agent build rule; no cmd.exe or PowerShell in between.
- Q: Where do outputs go? → A: out/r6-operator/<session>/ (gitignored); results are copied into docs/lab/engineering/rounds/round6/results/E-NN/ only by the runner itself, as in the agent-free pipeline.
- Q: Unknown verbs or extra flags? → A: Exit 2 (usage), or 5 (validation) for a schema-invalid argument; never ignored.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.
- Q: What is "the R6-002 runner self-test"? → A: A dry run of the runner's own planted census entry E93 (the MG-666 test fixture root, written by tests/r6/runner/plant.py) through `op plan` and `op run`. Lead decision, reversible.
- Q: How is the catalog read without starting a process for an invalid request? → A: The catalog is fetched once per session (child template `catalog`, recorded like every child) and cached in the session folder; every later request is validated against the cached catalog before any process starts. Lead decision, reversible.
- Q: How is a session named and created? → A: `--session NAME` (1-64 characters of letters, digits, `.`, `_`, `-`; anything else exits 5 naming `session`). `op plan` and the first `op studio` call create the session; `op plan` on an existing session exits 7; the other verbs need an existing session (exit 3 otherwise). `--sessions DIR` moves the session parent folder (tests); default out/r6-operator under the repository root. Lead decision, reversible.
- Q: How are the wrapper's tests written? → A: As CMake scripts (`cmake -P`), not Python harnesses (owner C++/CMake-first rule; tests/r6/operator/ is not an allowed Python place). Lead decision, reversible.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a studio command through the wrapper and have it recorded (Priority: P1)

A research session (or the lead) calls `op studio <command words> [options]` instead of calling `midigenesis_ws` directly. The wrapper checks the command and its options against the studio catalog, starts the child with an argv list from its template table in the session scratch folder with the Qt bin folder on PATH, records the child in the session transcript with its template id, and prints one JSON document with the child's exit code and envelope.

**Why this priority**: The recorded call is the basis of operator evidence (C20-R4) and drives the product only through the studio CLI (C20-R2).

**Independent Test**: `op studio info --input <song> --clock ... --seed 1` exits 0 and the transcript lists the child under template `studio`.

**Acceptance Scenarios**:

1. **Given** a session and a song in its scratch folder, **When** `op studio info --input <song>` runs, **Then** op exits 0, stdout holds `result.child_exit` 0 and the studio envelope, and the transcript holds one `child` record with template id `studio`, argv, exit code and stdout/stderr sha256.
2. **Given** an unknown command (`op studio no-such-command`) or an unknown op flag, **When** op runs, **Then** it exits 2 naming the command or flag, and the transcript gains no `child` record.
3. **Given** a known command with a parameter that is not in its schema, of the wrong form or a missing required one (`op studio analyze seeds --spec x --n abc`), **When** op runs, **Then** it exits 5 with the field named (`n`) in the diagnostic, and the transcript gains no `child` record.
4. **Given** a step whose child exits outside the expected set (`op studio info --input missing.mgl` exits 3), **When** op runs, **Then** op exits 0 with `result.outcome` `step_unexpected_exit` naming the step, and the child was started exactly once (one `child` record).

---

### User Story 2 - Plan, run, check and report an experiment entry (Priority: P1)

An operator runs `op plan <entry>`: the wrapper runs the R6-002 runner in dry-run mode, prints the command list (argv, expected exit codes and pinned binaries per step) and stores the plan's sha256 in the transcript header. `op run` then runs the runner for that entry once and checks every studio call the runner made against the plan's expected exit codes. `op status`, `op verify`, `op replay` and `op report` show the session state, check the transcript, re-execute the recorded children and report the recorded hashes and outcomes.

**Why this priority**: The plan-then-run order and the stop rule of the operator guide (MG-693) need these verbs.

**Independent Test**: On the runner's planted root, `op plan E93` then `op run` complete with outcome `completed`; `op verify`, `op replay`, `op report`, `op status` exit 0.

**Acceptance Scenarios**:

1. **Given** the planted root and a dev binary folder, **When** `op plan E93` runs, **Then** it exits 0 and prints the steps with argv, `expected_exit` and the pinned binary per step, and the transcript header records `plan_sha256` equal to the sha256 of the printed plan.
2. **Given** a planned session, **When** `op run` runs, **Then** the runner child is recorded with template `runner`, op exits 0 with outcome `completed`, and the runner's result outcome is reported.
3. **Given** a session, **When** `op verify` runs, **Then** it exits 0 with outcome `verified`; after a record is deleted or edited in a copy of the transcript, outcome `chain_broken` names the record.
4. **Given** a session, **When** `op replay` runs on the same build, **Then** it exits 0 with outcome `replayed` (exit codes and, for studio children, stdout sha256 identical); with a recorded build identity that differs from the current build and no `--cross-build`, it exits 7; with a recorded stdout sha256 that differs, outcome `replay_mismatch` names the record.
5. **Given** a session, **When** `op report` and `op status` run, **Then** each exits 0 and prints the recorded hashes, exit codes and outcomes exactly as recorded.
6. **Given** `op run`, `op status`, `op verify`, `op replay` or `op report` for a session that does not exist, **Then** op exits 3.

---

### User Story 3 - One exit-code table and one template table (Priority: P2)

A person scripting against the wrapper reads one exit-code table across the studio CLI and the wrapper, and one table of verbs and argv templates documented in op-cli.md.

**Independent Test**: governance checks compare the wrapper's exit codes with the R6-061 table and its verb and template tables with op-cli.md, each with planted failures.

**Acceptance Scenarios**:

1. **Given** the wrapper source, **When** `governance.r6_operator_exit_codes` runs, **Then** every exit code the wrapper declares is in the R6-061 table with the same meaning, no literal exit code appears outside the one table, and a planted extra code (11) or literal is rejected.
2. **Given** the wrapper and op-cli.md, **When** `governance.r6_operator_wrapper_table` runs, **Then** every verb and template id is documented and every documented one exists; a planted undocumented template is rejected.

### Edge Cases

- `op plan` for a session that already exists exits 7 (a session's plan is fixed once written).
- `op run` without a plan in the session exits 7 (the plan must be shown first, operator guide section 5).
- A runner exit code outside {0}: outcome `step_unexpected_exit` naming the step `runner`; a runner-made studio call whose exit is outside the plan's expected set for that step: outcome `step_unexpected_exit` naming the call's step index.
- A child that cannot be started (missing binary) is reported as exit 3 before anything is recorded.
- A binary folder whose CMake cache names no Qt folder (the evidence tree, where windeployqt put the runtime beside the binaries) gets PATH unchanged.
- Paths inside the root, the session scratch or the binary folder are recorded as `{root}/...`, `{scratch}/...`, `{bin}/...`; no home-directory path is written to the transcript.
- No verb records consent, raises a budget or opens a non-loopback connection; `studio provider select` is not in this feature's template table.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `python -I scripts/experiments/studio.py op <verb>` MUST offer the verbs `plan`, `run`, `status`, `replay`, `verify`, `report` and `studio`, from one verb table; any other verb or an unknown option exits 2 naming it.
- **FR-002**: Every child process MUST be started from one table of argv templates (template ids `catalog`, `version`, `studio`, `runner-dry-run`, `runner`), with an argv list (no shell), CREATE_NO_WINDOW and below-normal priority on Windows, the session scratch folder as working directory, the Qt bin folder of the binary folder's build tree prepended to PATH when its CMake cache names one, at most 4 children at once (the wrapper runs them one at a time), and never retried.
- **FR-003**: `op studio <words> [--<param> value]... [--input|--project|--score FILE]` MUST validate the command words and parameters against the session's cached catalog (`params_schema`: unknown property, type, enum, pattern, min/max length, required) before any process starts; unknown words exit 2; an invalid parameter exits 5 with `field <name>` in the diagnostic.
- **FR-004**: Every started child MUST be appended to `out/r6-operator/<session>/transcript.jsonl` (schema `mg.r6.operator.transcript/0`) as a `child` record with sequence number, verb, template id, argv (anchored paths), exit code, stdout and stderr sha256 and byte counts; the first record is the `header` (session, wrapper version, entry, plan sha256, build identity). The hash chain, redaction and per-file hashes are MG-737.
- **FR-005**: `op plan <entry> [--dev-bin DIR] [--root DIR]` MUST create the session, run the runner in dry-run mode, print the plan (entry, steps with step index, argv, `expected_exit` (the exit code the dry run observed), program and configuration with the binary's version source commit) and write its sha256 into the header.
- **FR-006**: `op run --session S [--bin-root DIR]` MUST run the runner once for the planned entry (registered when `--bin-root` is given, else the planned dry run) and report outcome `completed` or `step_unexpected_exit` with the step; it never retries.
- **FR-007**: `op verify` MUST check the transcript structure (header first, contiguous sequence numbers, known kinds and template ids, required fields) and report `verified` or `chain_broken` with the first bad record; `op replay` MUST re-run each recorded child in a fresh scratch copy and report `replayed` or `replay_mismatch` with the first differing record, and refuse with exit 7 when the build identity differs unless `--cross-build`; `op status` and `op report` MUST print the session state and the recorded hashes and outcomes unchanged.
- **FR-008**: The wrapper MUST use only the R6-061 exit codes (0 ok, 1 internal, 2 usage, 3 io, 5 validation, 7 refused) from one table; negative verdicts travel in `result.outcome` with exit 0.
- **FR-009**: stdout MUST be one JSON document (`{"schema":"mg.r6.operator/0","verb":...,"ok":...,"result"|"error":...}`), diagnostics go to stderr.
- **FR-010**: The verb table, the template table, the transcript record schema and the exit-code mapping MUST be documented in docs/lab/engineering/rounds/round6/operator/op-cli.md, and the operator guide's command table MUST mark the delivered verbs and scripts/experiments/studio.py `exists`.
- **FR-011**: Four named tests: `governance.r6_operator_wrapper_table`, `governance.r6_operator_wrapper_schema`, `governance.r6_operator_exit_codes`, `cli.r6_operator_wrapper_smoke`, as CMake scripts with planted negative cases.
- **FR-012**: The wrapper MUST stay offline: no verb records consent, raises a budget, selects a provider or opens a network connection.

### Key Entities

- **Session**: folder out/r6-operator/<session>/ with transcript.jsonl, plan.json, catalog.json, scratch/.
- **Template**: id, argv pattern, kind of child.
- **Transcript record**: header | child | verdict.
- **Plan**: entry, runner argv, steps (index, argv, expected_exit, program, config, binary source commit).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of started children appear in the transcript with their template id (smoke test counts children against transcript records).
- **SC-002**: 0 processes started for unknown and schema-invalid requests (transcript child count unchanged), with the field named in 100% of the schema cases tested.
- **SC-003**: A failing step is started exactly once and yields exit 0 with `step_unexpected_exit`.
- **SC-004**: Every verb is exercised with its documented exit code, and the wrapper source declares 0 codes outside the R6-061 table (planted 11 rejected).
- **SC-005**: The four named tests pass.

## Assumptions

- `op.py <verb>` in the operator guide (MG-693) and in later plan entries (MG-737, MG-752, MG-810) names this same entry point, `python -I scripts/experiments/studio.py op <verb>`; there is no separate op.py file (owner rule: few readable Python files).

- scripts/experiments/evidence.py does not exist yet; its template is added by the feature that writes it (the table is open for later rows, like `new-experiment`/`freeze` of MG-752).
- The runner's `--dry-run` executes the analysis with dev binaries; its attempts.jsonl call list is the plan's step list.
- Replay compares exit codes for runner children and exit code plus stdout sha256 for studio children (studio calls with `--clock` and `--seed` are byte-stable, MG-662); full agent-free replay is MG-740.
- No own exit codes: the earlier tool-local codes 20-24 are replaced by the R6-061 table and `result.outcome` values.
- A paid or live-local operator run is an optional extension, not part of pass.
