# Feature Specification: Python studio client and experiment scaffold for research sessions

**Feature Branch**: `feat/mg-866-752-pytests-client-exp` (group branch: MG-866, MG-752, MG-784, MG-815, MG-818)

**Created**: 2026-12-06

**Status**: Draft (pipelined: specify..analyze now; implement waits until MG-740 is on main, schedule rule 2)

**Input**: User description: "MG-752 (R6-196): a stdlib-only client the research session's own scripts import, typed
wrappers per catalogued studio command, recorded calls in the operator transcript, `op new-experiment` scaffold with the
23-field preregistration form, `op freeze` with integrity refusals and a reproducibility lint that reports, the runner's
`--entry` option for frozen research experiments, a scripted session driver, a project skill, and two acceptance tests
(authored-script replay, client/CLI parity)." Scope and acceptance: ledger entry MG-752.

Predecessors: MG-666 (runner), MG-659 (R6-004 songs), MG-656, MG-662 (studio CLI), MG-684 (command catalog), MG-697
(batch/script mode), MG-738 (studio CLI guide and cookbook, in this branch), MG-729 (operator wrapper), MG-737 (hash-chained
transcript, on main), MG-740 (agent-free replay; specified, not yet implemented on main), MG-651, MG-652.

## Naming note (plan entry vs current tree)

The plan entry predates the owner's 2026-12-05 rename and the "few readable Python files" rule. Mapping used here
(reversible lead decision): `scripts/r6/studio_client.py` and `scripts/r6/studio_api.py` -> the client section and a
generated wrapper block inside `scripts/experiments/studio.py`; `scripts/r6/run_experiment.py` ->
`scripts/experiments/run_experiment.py`; `scripts/r6/operator/scaffold.py`, `script_lint.py` and `templates/` -> the
`op new-experiment` and `op freeze` verbs and their templates in `scripts/experiments/studio.py`; `op.py` -> the existing
`python -I scripts/experiments/studio.py op <verb>` entry point. The acceptance item "studio_api.py equals a fresh
generation from the catalog" applies to the generated wrapper block.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A research script calls the studio through typed functions (Priority: P1)

A research session writes a Python script that imports the client, opens a session and calls studio commands as typed
functions; a misspelt command or an invalid argument fails before any program starts, naming the field; every call is
recorded in the operator transcript so the call list can be replayed agent-free later.

**Why this priority**: it is the base the scaffold, the lint and both acceptance tests build on.

**Independent Test**: `governance.r6_studio_client_catalog`, `governance.r6_studio_client_schema`,
`cli.r6_studio_client_smoke`.

**Acceptance Scenarios**:

1. **Given** the command catalog from `midigenesis_ws studio --help --json`, **When** the generated wrapper block is
   regenerated, **Then** it equals the committed block, and every catalogued command has exactly one wrapper.
2. **Given** an unknown command or an argument that violates the command's closed schema, **When** the client is called,
   **Then** it raises a client error naming the command or field and no program is started (the transcript records a
   rejection, no child).
3. **Given** a session on a scratch copy of an R6-004 song with a `mock:` provider, **When** a script makes calls,
   **Then** each returns a typed result over the `mg.studio.cli/1` envelope, failed calls raise an error carrying exit
   code and diagnostic code, and each call appears in the transcript with command id, arguments digest, exit code,
   envelope sha256 and revision content hash.

---

### User Story 2 - A new experiment is scaffolded, frozen and run (Priority: P1)

A research session runs `op new-experiment <name>`, edits the draft preregistration, `run.py` and `fixtures.json`, runs
`op freeze <name>` and then the runner with `--entry docs/lab/experiments/<name>/prereg.md`.

**Why this priority**: preregistration integrity is the experiment harness's purpose.

**Independent Test**: `governance.r6_experiment_scaffold`, `governance.r6_experiment_freeze`,
`governance.r6_experiment_script_lint`.

**Acceptance Scenarios**:

1. **Given** an empty experiment name in a scratch worktree root, **When** `op new-experiment` runs, **Then**
   `prereg.md` holds all 23 fields of the docs/lab/round6/experiments-r6.md entry form (empty values), `run.py` uses the
   client, `fixtures.json` lists paths with sha256 and `results/` exists; the draft validates against the 23-field form.
2. **Given** a draft with one empty field, a cost class other than `offline`, or a fixture whose sha256 differs,
   **When** `op freeze` runs, **Then** it refuses (exit 7) naming the field, the cost class or the fixture.
3. **Given** a `run.py` with planted hazards (unseeded random, wall-clock read, file read not in fixtures.json,
   subprocess or socket import, hash-order-dependent output), **When** freeze runs, **Then** every hazard is recorded as
   a lint finding in `prereg.lock.json` and freeze still succeeds (the lint reports, it never refuses).
4. **Given** a frozen experiment, **When** `prereg.md`, `run.py` or `fixtures.json` changes after freeze, **Then** the
   runner with `--entry` refuses the changed frozen entry.
5. **Given** the scripted session driver, **When** it performs scaffold, freeze and run on the mock provider, **Then**
   the run completes and the transcript holds every call.

---

### User Story 3 - Authored scripts replay agent-free (Priority: P2)

The verification test `cli.r6_operator_authored_replay` runs the driver-authored script set (templates x cookbook
families x the 24 R6-004 songs, deduplicated by content hash) plus planted hazard scripts, replays each recorded call
list agent-free and script-free on a fresh scratch copy (R6-185, MG-740) and re-executes each frozen script.

**Why this priority**: it replaces the cut experiment entries E53 and E55 (lead decision D4); it needs MG-740's replay.

**Independent Test**: `cli.r6_operator_authored_replay`.

**Acceptance Scenarios**:

1. **Given** every lint-clean non-hazard script, **When** it is replayed, **Then** per-call identity is 100% (exit code,
   stdout sha256, output file sha256, revision content hash), re-execution gives identical result files and 0
   unrecorded calls.
2. **Given** each planted hazard script (including post-processing after the last recorded call), **When** it is linted
   and replayed, **Then** it is flagged by the lint or reported as a mismatch.

---

### User Story 4 - Client and CLI agree (Priority: P2)

`cli.r6_studio_client_cli_parity` calls every catalogued studio command with its catalog example and its refusal cases
(locked unit, stale base, consent absent, budget exhausted, schema-invalid input) once through the client and once as a
direct `midigenesis_ws studio` call.

**Independent Test**: `cli.r6_studio_client_cli_parity`.

**Acceptance Scenarios**:

1. **Given** each catalog example and refusal case, **When** run both ways on equal scratch copies, **Then** envelopes,
   revision content hashes and error classes are 100% identical. Schema-invalid input is refused by the client before
   any process starts and by the CLI with exit 5; both are classed as validation errors.

### Edge Cases

- `midigenesis_ws` absent from the build: the tests that need it print `skip: midigenesis_ws not built` plus their OK
  line (lead chore rule).
- A provider argument other than `mock:` or `replay:` is refused by the client (operator evidence is offline).
- The catalog changes (a new command): the wrapper block check fails until the block is regenerated.
- A script that reads its own fixture by a path not listed in `fixtures.json`: lint finding, not a refusal.
- An experiment name that is not `[a-z0-9-]+` or already exists: refused, nothing written.
- These are verification checks (weight by_construction); they never support a paper claim.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The client MUST be standard-library Python run with `python -I`; a script template MUST insert the
  repository's `scripts/experiments` folder into `sys.path` explicitly.
- **FR-002**: The client MUST open sessions through the operator wrapper's command templates in-process (same templates,
  transcript and diagnostic codes as `op`).
- **FR-003**: The client MUST load the catalog from `midigenesis_ws studio --help --json` and validate every request
  against the command's closed schema before starting any program; errors name the command or field.
- **FR-004**: The generated wrapper block MUST hold one typed function per catalogued command, results as dataclasses
  over the `mg.studio.cli/1` envelope and errors as a StudioError with exit code and diagnostic code; a regeneration
  check MUST compare it to a fresh generation.
- **FR-005**: Provider arguments MUST be limited to `mock:` and `replay:` forms.
- **FR-006**: Every client call MUST append a transcript record with command id, arguments digest, exit code, envelope
  sha256 and revision content hash (transcript version 1 of MG-737; no model text).
- **FR-007**: `op new-experiment <name>` MUST create `docs/lab/experiments/<name>/` in the calling worktree with
  `prereg.md` (the 23 fields), `run.py` (client template), `fixtures.json` and `results/`.
- **FR-008**: `op freeze <name>` MUST refuse (exit 7) on an empty field, a non-offline cost class or a fixture hash
  mismatch; it MUST run the reproducibility lint (AST scan of run.py and its local imports) and record its findings
  without refusing, then write `prereg.lock.json` with the sha256 of prereg.md, run.py and fixtures.json and the findings.
- **FR-009**: The runner MUST accept `--entry docs/lab/experiments/<name>/prereg.md` (additive) and check the lock as it
  checks E-NN hashes, refusing a changed frozen entry.
- **FR-010**: A scripted non-LLM session driver in `tests/r6/operator/driver/` MUST perform scaffold, freeze, plan and
  run for the tests; a project skill `.claude/skills/r6-new-experiment/SKILL.md` MUST walk a session through the same.
- **FR-011**: `cli.r6_operator_authored_replay` and `cli.r6_studio_client_cli_parity` MUST implement User Stories 3 and 4.
- **FR-012**: Offline only: no provider call, no network, 0 USD; no product code change (research experiments never
  touch product code).

### Key Entities

- **Client call record**: command id, arguments digest, exit code, envelope sha256, revision content hash.
- **Experiment folder**: prereg.md, run.py, fixtures.json, results/, prereg.lock.json.
- **Lint finding**: rule id (unseeded-random, wall-clock, unlisted-read, subprocess-or-socket, hash-order), file, line.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of catalogued commands have a wrapper; the committed block equals a fresh generation.
- **SC-002**: 100% of planted invalid requests are refused before any program starts, naming the field.
- **SC-003**: Freeze refuses 3 of 3 planted integrity defects and records 5 of 5 planted lint hazards.
- **SC-004**: Authored replay: 100% per-call identity for lint-clean scripts, 0 unrecorded calls, every hazard flagged.
- **SC-005**: Client/CLI parity: 100% identical envelopes, revision hashes and error classes.
- **SC-006**: `ctest --preset windows-msvc-release -R "^(governance\.r6_studio_client_catalog|governance\.r6_studio_client_schema|governance\.r6_experiment_scaffold|governance\.r6_experiment_freeze|governance\.r6_experiment_script_lint|cli\.r6_studio_client_smoke|cli\.r6_operator_authored_replay|cli\.r6_studio_client_cli_parity)$"` passes.

## Assumptions

- MG-740 provides `op replay` (agent-free, script-free) before implement starts; until then this feature stops after
  analyze (schedule rule 2).
- Tests are `cmake -P` drivers under tests/r6/operator/ (like the wrapper and transcript tests) that run the Python
  client with `python -I`; no Python test file is added outside the allowed places.
- docs/lab/experiments/ is research-owned; the scaffold writes there only when a research session calls it; tests write
  into scratch roots.
