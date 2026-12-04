# Feature Specification: Studio CLI core - command family, JSON envelope, exit codes, dry run

**Feature Branch**: `feat/mg-662-studio-cli-core`

**Created**: 2026-12-04

**Status**: Draft

**Input**: MG-662 (R6-061), theme T15 (Scriptable studio CLI for experiments). Informs paper reasons C20-R2 and C20-R4
(inventory.md); moves no claim reason.

## Why

Experiments, agents and people need one fixed, deterministic JSON interface that reaches the song workspace without the
desktop studio, so an experiment isolates the product behind a fixed interface (C20-R2) and leaves a recorded trail of
every intermediate result (C20-R4). Basis: Wilson et al. 2014, doi:10.1371/journal.pbio.1001745 (automate repetitive
work with scripts); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (avoid manual steps, record every intermediate
result).

**Who**: people and agents using the MidiGenesis command line and MCP tools, and experiment runners.

## Clarifications

### Session 2026-12-04

- Q: Where does the command live? → A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free mg_studio_cli library (src/cli/studio_*.cpp), persistent store injected by src/cli_ws/studio_host.cpp; `midigenesis` itself stays mg_core-only.
- Q: Dry run? → A: `--dry-run` runs the command against an in-memory copy (MemoryWorkspaceStore) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give.
- Q: Why not extend `midigenesis`? → A: It must link only mg_core and has no workspace store; the studio family needs the store adapter, so it lives in midigenesis_ws while its logic stays Qt-free. Research commands that other blocks first named on `midigenesis` (adherence, reproduce, lab, validity, bench, cost, critique-check, theory, mgl grammar) are registered here as `studio <group> <verb>` instead.
- Q: Which exit codes are new? → A: 1 internal error (a bug, never a verdict), 8 consent required, 9 budget, 10 provider failure; 0 and 2-7 keep their midigenesis_ws meaning so existing scripts do not change.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One JSON envelope and one exit-code table (Priority: P1)

An experiment script runs `midigenesis_ws studio <command>` (or the Qt-free `midigenesis_studio_core studio <command>`)
and always receives exactly one JSON document on standard output in the `mg.studio.cli/1` envelope, with diagnostics on
standard error and an exit code taken from one documented table.

**Why this priority**: every later Round 6 instrument adds a row to this command family; without a fixed envelope and
exit-code table no script can rely on it.

**Independent Test**: core.r6_studio_envelope, core.r6_studio_exit_codes and core.r6_exit_table_unified run the
command family in memory and compare its output with the published schema and the documented table.

**Acceptance Scenarios**:

1. **Given** a song loaded from a fixture, **When** `studio info --json` runs, **Then** stdout holds one JSON document
   that validates against `docs/cli/schema/studio-envelope.schema.json` with `ok: true`, `result`, `revision`,
   `content_hash` and `warnings`, and the exit code is 0.
2. **Given** an unknown studio command or a malformed request document, **When** it runs with `--json`, **Then** stdout
   holds one envelope with `ok: false` and `error{code,message}`, the exit code is the one the table documents for that
   error code (2 usage, 4 parse), and nothing is written.
3. **Given** the command registration table, **When** a registered command declares an exit code that is not in the
   table (for example 11), **Then** the registration check reports it and core.r6_studio_exit_codes fails.
4. **Given** every error code the studio family can report, **When** it is mapped to an exit code, **Then** it maps to
   exactly one code of the table and the documentation lists that pairing.
5. **Given** the documented exit-code table, **When** core.r6_exit_table_unified compares the legacy `midigenesis`
   codes (0, 2-6), the workspace codes (0, 2-7) and the studio codes (0-10), **Then** a number that carries a different
   meaning in two binaries fails the test.
6. **Given** a verdict-bearing check that ran (for example a later "diverged" result), **When** it finishes, **Then**
   the verdict is reported in `result.outcome` with exit 0, never as a new numeric code.
7. **Given** a request whose `base_revision` is not the head of the addressed branch, **When** it runs, **Then** the
   envelope carries `ok: false` with `ws.service.stale`, the exit code is 7 and nothing is written.
8. **Given** an output file that already exists, **When** `studio snapshot --out FILE` runs without `--overwrite`,
   **Then** the envelope carries `ok: false` with `studio.output.exists`, the exit code is 7 and the file is unchanged.

---

### User Story 2 - Dry run and deterministic output (Priority: P1)

A script previews a change with `--dry-run` and repeats a run with the same `--clock` and `--seed` to get identical
bytes.

**Why this priority**: a preview that changes a project, or output that differs between identical runs, breaks the
recorded trail experiments depend on.

**Independent Test**: core.r6_studio_dry_run (in memory) and cli.r6_studio_core / cli.r6_studio_deterministic (through
the executables on a temporary project).

**Acceptance Scenarios**:

1. **Given** a project directory and a write command, **When** it runs with `--dry-run`, **Then** the sha256 of every
   file in the project directory is the same before and after, the envelope carries `dry_run: true`, the proposed
   result and content hash, and the exit code equals the one the real run gives.
2. **Given** a dry run that would write an output file, **When** it runs, **Then** no output file is created.
3. **Given** the same input, `--clock` and `--seed`, **When** a command runs twice, **Then** stdout and every JSON
   file the command writes are byte-identical (keys sorted, every timestamp taken from `--clock`).
4. **Given** an invalid `--clock` or `--seed` value, **When** a command runs, **Then** it exits 2 with a usage error
   and writes nothing.

---

### User Story 3 - The same commands in the Qt-free host (Priority: P2)

An experiment's core-only arm runs the same command table through `midigenesis_studio_core`, which is built by the
core-only presets and holds the song in memory, loaded from an input file.

**Why this priority**: the core-only arm needs the studio commands without Qt; results must match the full host.

**Independent Test**: core.r6_studio_core_host (in the core-only preset) and cli.r6_studio_core_host_parity.

**Acceptance Scenarios**:

1. **Given** the same input song file, **When** the realise command (`studio snapshot --out FILE.mid`) runs through
   `midigenesis_ws` and through `midigenesis_studio_core` with the same options, **Then** stdout and the written SMF
   are byte-identical.
2. **Given** `midigenesis_studio_core`, **When** a command needs the persistent project store (for example `--project
   DIR`), **Then** it exits 7 with error code `studio.host.no_persistent_store` and writes nothing.
3. **Given** `midigenesis_studio_core --version --json`, **When** it runs, **Then** it prints the R6-003 build
   provenance fields (compiler, fpMode, buildType, engineVersion, sourceCommit, qt) through the same helper as the
   other binaries.
4. **Given** the build configuration, **When** it is configured, **Then** `midigenesis_studio_core` links exactly the
   studio command library and the core, the studio command library links only the core and the MCP tool library,
   `mg_ws_cli` may link `mg_core`, `mg_workspace_qt` and the studio command library, and a violation stops the
   configure step.

---

### User Story 4 - Workspace tools start without the Qt folder on PATH (Priority: P3)

A person or runner starts `midigenesis_ws` or `midigenesis_ws_mcp` from a release build without adding the Qt bin
folder to PATH.

**Why this priority**: experiment runners call the binaries from clean environments.

**Independent Test**: cli.r6_ws_starts_without_qt_path.

**Acceptance Scenarios**:

1. **Given** a release build, **When** `midigenesis_ws --version --json` and `midigenesis_ws_mcp --version --json`
   run with the Qt bin folder removed from PATH, **Then** both exit 0 and print their version object, because the
   build deployed the Qt runtime next to them.
2. **Given** a build where the deployment tool is not available, **When** the configure step runs, **Then** it prints
   a message naming the Qt bin folder that must be on PATH, and the test reports that message instead of passing
   silently.

### Edge Cases

- Request larger than 1 MiB: refused with `ws.command.size`, exit 4, nothing executed.
- `--request` positional command words that disagree with the request's `command`: usage error, exit 2.
- `base_revision` that is not the branch head: `ws.service.stale`, exit 7, nothing written.
- An output path that already exists: refused, exit 7, unless `--overwrite`.
- An unexpected internal failure: exit 1 (`studio.internal`), never presented as a verdict.
- A request field that claims another actor is ignored: the caller is always the person (CLI host).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command family MUST be reachable as `midigenesis_ws studio <group> <verb>` and
  `midigenesis_studio_core studio <group> <verb>` (single-word commands such as `info` have no verb); the legacy
  `midigenesis` CLI keeps only its legacy commands, and research commands later blocks first named on `midigenesis`
  are registered as `studio <group> <verb>` rows instead.
- **FR-002**: Every studio command MUST accept a request envelope `{command, params, base_revision?}` (from command
  words and options, or from `--request FILE|-`) and answer with the `mg.studio.cli/1` response envelope
  `{ok, result|error{code,message}, revision, content_hash, warnings}`; with `--json` stdout holds exactly that one
  document and diagnostics go to stderr. `revision` and `content_hash` name the head of the addressed branch (default
  `main`) after the command and are null when no song could be opened; `warnings` is always an array.
- **FR-003**: The response schema MUST be published as `docs/cli/schema/studio-envelope.schema.json` and every
  response MUST validate against it.
- **FR-004**: One exit-code table MUST hold: 0 ok, 1 internal error, 2 usage, 3 I/O, 4 parse, 5 validation, 6 export,
  7 refused/stale/locked, 8 consent required, 9 budget, 10 provider failure without fallback; 0 and 2-7 keep their
  `midigenesis_ws` meanings and 0, 2-6 agree with the legacy `midigenesis` meanings.
- **FR-005**: Every error code MUST map to exactly one exit code of the table; each registered command MUST declare its
  exit codes, and a declaration outside the table MUST fail the registration check.
- **FR-006**: Verdicts of checks that ran MUST be reported in `result.outcome` with exit 0; a new numeric code (11+)
  needs an amendment of the table.
- **FR-007**: `--dry-run` MUST run the command on an in-memory copy, persist nothing, write no output file, report the
  proposed result and content hash, and exit with the code the real run would give.
- **FR-008**: With `--clock <utc>` and `--seed <n>` every identifier, timestamp and generated value MUST derive from
  those values, so identical runs give byte-identical stdout and JSON files; JSON keys are always sorted and no
  wall-clock time is written unless no `--clock` is given.
- **FR-009**: The registration table MUST be the only command table of the studio family; the first commands are
  `info`, `snapshot` (with `--out` realising the head as SMF, score JSON or project file) and `do <workspace command>`
  (pass-through to the shared workspace command contract with the host bound as the person).
- **FR-010**: `midigenesis_studio_core` MUST build in the core-only presets, run the same command table on an
  in-memory song loaded from `--input FILE`, write outputs only to explicit paths, and refuse persistent-store
  requests with exit 7 `studio.host.no_persistent_store`.
- **FR-011**: `midigenesis_studio_core --version [--json]` MUST print the R6-003 build provenance through the shared
  helper.
- **FR-012**: Link allowlists MUST be enforced at configure time: `midigenesis_studio_core` -> exactly the studio
  command library and the core; studio command library -> only the core and the MCP tool library; `mg_ws_cli` ->
  `^(mg_core|mg_workspace_qt|mg_studio_cli)$`; the existing `midigenesis` and MCP checks stay unchanged; the core never
  links Qt.
- **FR-013**: The release build MUST deploy the Qt runtime next to `midigenesis_ws` and `midigenesis_ws_mcp`; where
  deployment is not possible the build MUST print a message naming the missing Qt bin folder.
- **FR-014**: The studio family MUST stay offline: zero outbound connections, no provider contact, 0 USD.
- **FR-015**: The command family MUST be documented in `docs/cli/studio-cli.md`, including the one exit-code table for
  all three binaries and the error-code to exit-code pairs.

### Key Entities

- **Request envelope**: command name, params object, optional base revision.
- **Response envelope**: schema id, ok flag, result or error (code, message), revision, content hash, warnings, dry-run
  flag.
- **Exit-code table**: number, meaning key, description, per binary (legacy, workspace, studio).
- **Command registration row**: command words, summary, declared exit codes, whether it writes, whether it needs the
  persistent store.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of studio responses in the named tests validate against the published envelope schema.
- **SC-002**: 0 changed bytes in any project file after a dry run (sha256 of every file equal before and after).
- **SC-003**: 2 identical runs (same input, clock and seed) give 0 differing bytes in stdout and in written JSON files.
- **SC-004**: 100% of studio error codes map to exactly one documented exit code; 0 exit numbers carry different
  meanings across the three binaries.
- **SC-005**: The realise command gives 0 differing bytes in stdout and SMF between the full and the Qt-free host.
- **SC-006**: Both workspace executables start with exit 0 with the Qt bin folder absent from PATH.
- **SC-007**: All 9 named tests pass: core.r6_studio_envelope, core.r6_studio_exit_codes, core.r6_studio_dry_run,
  cli.r6_studio_core, cli.r6_studio_deterministic, core.r6_studio_core_host, cli.r6_studio_core_host_parity,
  cli.r6_ws_starts_without_qt_path, core.r6_exit_table_unified.

**Failure that must be detectable**: a dry run changes any project file, two identical runs differ in stdout, an error
code has no documented exit code, or the core library links Qt. Any of these means not done.

## Assumptions

- The studio family is a shipped product feature (user documentation, catalog versioning by later features), not
  experiment plumbing; it keeps the studio's offline, consent, lock and approval rules.
- Predecessors R6-001, R6-003 (build provenance helper), R6-249 and R6-250 are on main or not needed for this slice.
- Only `info`, `snapshot` and `do` are in scope; later features add rows to the registration table.
- Qt-free core and `python -I` for every Python check are constitution constraints.
