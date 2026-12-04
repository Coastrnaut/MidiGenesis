# Implementation Plan: Studio CLI core - command family, JSON envelope, exit codes, dry run

**Branch**: `feat/mg-662-studio-cli-core` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/662-mg-662-studio-cli-core-command-family-json-envelope-exi/spec.md`
(MG-662, R6-061; predecessors R6-001, R6-003, R6-249, R6-250)

## Summary

Add the `studio` command family as a small Qt-free core that every later Round 6 block builds on: the request and
response envelope `mg.studio.cli/1` (`{command, params, base_revision?}` -> `{ok, result|error{code,message}, revision,
content_hash, warnings}`), `--json` (one JSON document on stdout, diagnostics on stderr), `--request FILE|-`,
`--dry-run`, `--clock <utc>` and `--seed <n>` for deterministic output (sorted keys, no wall-clock time unless asked),
the one exit-code table of the round, a registration table (the only command table of Round 6), the first commands
`studio info`, `studio snapshot` and `studio do <workspace command>`, and a second, Qt-free host executable
`midigenesis_studio_core` that runs the same table on an in-memory song. The studio CLI is a shipped product feature
(R6-090 deliverable (d)), listed in the user documentation (R6-072), versioned with the catalog (R6-062), keeps the
studio's offline, consent, lock and approval rules, and is the interface the desktop operator session (R6-181, R6-196)
and every experiment script call.

## Technical Context

**Language/Version**: C++20 (MSVC, Visual Studio 18 2026 generator), CMake presets; Python 3 (`python -I`, standard
library only) for executable-level tests
**Primary Dependencies**: mg_core (workspace service, shared command contract, legacy import, SMF writer, build
provenance helper), mg_mcp (linked as the adapter layer, unchanged); Qt 6 only in the persistent host (mg_ws_cli)
**Storage**: MemoryWorkspaceStore (Qt-free host and `--input` mode); SQLite workspace store with project lock (full host
`--project` mode)
**Testing**: CTest; Qt-free test programs in the `mg_core_tests` runner (core.*), Python drivers of the executables
(cli.*), a CMake script for the PATH test
**Target Platform**: native Windows x64
**Project Type**: desktop application with command-line tools
**Performance Goals**: none gated (see Known issues)
**Constraints**: Qt-free mg_core and mg_studio_cli; offline (zero outbound connections); deterministic bytes under
`--clock`/`--seed`; request size bound 1 MiB; no credentials in output or evidence
**Scale/Scope**: three commands, two hosts, eleven exit codes, nine named tests

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets only; windeployqt is the Qt-shipped deployment tool. PASS
- II Local-first, offline, deterministic core: studio logic Qt-free and network-free; `--clock`/`--seed` make bytes
  reproducible. PASS
- III Modular engines, safe optional integrations: no provider code; codes 8-10 are reserved table rows only. PASS
- IV Verified MIDI correctness: SMF produced by the existing core writer; parity test compares bytes. PASS
- V Test-first: nine named tests written before the code they guard. PASS
- VI Honest quality: verdicts reported in `result.outcome`, never disguised as errors. PASS
- VII Provenance/privacy/licence: no credentials; output paths are not echoed in stdout; MIT unchanged; no attribution. PASS
- Studio 2.0 durable composition: every change goes through WorkspaceService and the shared command contract with the
  host bound as the person; writes take the project lock and health guard; no competing mutable score. PASS

## Design

### Envelope (contracts/studio-cli.md, docs/cli/schema/studio-envelope.schema.json)

- Request: `{"schema"?: "mg.studio.cli/1", "command": "<words>", "params": {...}, "base_revision"?: "<revision id>"}`.
  Command-line options are sugar for params (`--branch`, `--revision`, `--out`, `--format`, `--overwrite`,
  `--params JSON`); `--request FILE|-` reads the whole request (bound 1 MiB, `ws.command.size` exit 4); command words
  given next to `--request` must equal its `command` (else `studio.usage.request_mismatch`, exit 2).
- Response: `{"schema": "mg.studio.cli/1", "command", "ok", "result"|"error"{code,message}, "revision",
  "content_hash", "warnings": [], "dry_run"}`; `revision`/`content_hash` are the head of the addressed branch (default
  `main`) after the command, or null when no song was opened. Keys sorted (core Json is a sorted map), dumped with
  indent 1, one trailing newline.
- Run options (never params): `--json`, `--dry-run`, `--clock`, `--seed`, `--project DIR`, `--input FILE`.

### Exit-code table (owned here; docs/cli/studio-cli.md)

0 ok, 1 internal, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused (stale, locked, in use, existing target,
no persistent store), 8 consent_required, 9 budget, 10 provider_failure. Legacy `midigenesis`: 0, 2-6 with the same
meaning keys (6 = generation or export failure, key `export`). `midigenesis_ws`: 0, 2-7. The mapping function
`exitCodeFor(errorCode)` moves from ws_cli.cpp into mg_studio_cli verbatim (existing workspace codes keep their
numbers) and gains the studio codes (`studio.internal` 1, `studio.usage.*` 2, `studio.io.*` 3, `studio.parse.*` 4,
`studio.consent.*` 8, `studio.budget.*` 9, `studio.provider.*` 10, `studio.host.no_persistent_store` and
`studio.output.exists` 7); `mg::wscli::exitCodeFor` delegates to it, so there is one source.

### Registration table

Row: command words, summary, writes (predicate over params), needs persistent store, declared exit codes, handler.
`Registry::validate()` refuses an empty name, a duplicate, a declared code outside the table
(`studio.registry.exit_code`) and a declaration without 0, 1 and 2. The built-in registry holds `info`, `snapshot`,
`do`; later features append rows (one file each, picked up by src/cli/studio_sources.cmake).

### Commands

- `studio info`: workspace id/title/createdAt, branches (name, kind, head, archived), head of the addressed branch.
- `studio snapshot [--branch B | --revision R] [--out FILE [--format mid|json|mgproj] [--overwrite]]`: revision,
  sequence, score hash, content hash, track and note counts; with `--out` the head is realised (SMF, canonical score
  JSON or project file) and the result carries `output{format, bytes, sha256, written}` (never the path, so two hosts
  writing to different paths print identical stdout). Outputs are refused inside a project directory, when the parent
  folder is missing (exit 3) or when the file exists without `--overwrite` (exit 7).
- `studio do <workspace command> [--params JSON]`: builds `mg.workspace.command/1` and runs the shared
  `executeCommand` with `hostActor(Host::Cli)`; result passed through, errors keep their workspace codes. Write
  commands (branch.create, change.commit, revision.restore, checkpoint.create) open the store for writing.

### Hosts

- Core (mg_studio_cli): `run(args, host, out, err, in, registry)`. `--input FILE` loads the song into a
  MemoryWorkspaceStore (readLegacy + importLegacy, format by extension, `--seed` passed to the MGL compiler).
  `--clock` fixes the service clock and the id generator clock; `--seed` drives a splitmix64 random source of the id
  generator, so identifiers and timestamps are reproducible. Without them, system time and random_device.
- `midigenesis_studio_core` (src/cli/studio_core_host_main.cpp): `--version [--json]` via `mg::thisBuild()`; otherwise
  `run()` with a host that has no project opener, so `--project` (or a row needing the persistent store) exits 7
  `studio.host.no_persistent_store`.
- `midigenesis_ws studio ...` (src/cli_ws/studio_host.cpp): host with a project opener: read commands open SQLite
  read-only without the lock; write commands take the project lock (`ws.cli.in_use` exit 7 when held) and the health
  guard; dry runs byte-copy the committed database and its write-ahead journal (never the shared-memory index) into a
  scratch folder under the system temp directory, run there and delete it; SQLite never opens the project itself, and
  a lock held by another writer (probed before and after the copy) refuses the dry run with `ws.cli.in_use` (7), the
  code the real write would get.

### Build (src/CMakeLists.txt, src/cli/studio_sources.cmake, src/cli_ws/CMakeLists.txt)

- `mg_studio_cli` STATIC from `MG_STUDIO_CLI_SOURCES` (glob `src/cli/studio_*.cpp`, minus the host main), PUBLIC links
  `mg_core mg_mcp`, allowlist `^(mg_core|mg_mcp)$`; declared outside the Qt block.
- `midigenesis_studio_core` links `mg_studio_cli mg_core`; check: the link list is exactly that set.
- `mg_ws_cli` gains studio_host.cpp and links mg_studio_cli; allowlist `mg_ws_cli:^(mg_core|mg_workspace_qt|mg_studio_cli)$`.
  `midigenesis`, mg_mcp and midigenesis_mcp checks unchanged.
- Qt deployment: a custom command per configuration runs `windeployqt --release|--debug --no-translations
  --no-compiler-runtime` on midigenesis_ws and midigenesis_ws_mcp (one invocation, stamp file per config, target
  `mg_ws_qt_deploy` in ALL). When the windeployqt tool is not found, configure prints a warning naming the Qt bin folder
  and the PATH test fails with that message.

### Tests (tests/cli/studio/core/, registered in tests/core/CMakeLists.txt and tests/cli/CMakeLists.txt)

| Test | Kind | What it proves |
|------|------|----------------|
| core.r6_studio_envelope | C++ `r6_studio_core_check envelope` | every response (ok, usage, parse, unknown) validates against the schema file; one document on stdout |
| core.r6_studio_exit_codes | C++ `... exit_codes` | registry validates; a row declaring 11 fails; studio codes map as documented; workspace codes unchanged; observed exits within declarations |
| core.r6_studio_dry_run | C++ `... dry_run` | input bytes unchanged, no output file, same exit code as the real run, host told dryRun |
| core.r6_studio_core_host | C++ `... core_host` | no-opener host refuses `--project` with 7; snapshot realises SMF in memory |
| core.r6_exit_table_unified | C++ `... exit_table docs/cli/studio-cli.md` | doc table equals code tables; no number with two meanings |
| cli.r6_studio_core | Python | temp project: info/do/snapshot, dry run hashes, stale base revision 7, errors |
| cli.r6_studio_deterministic | Python | two runs with same clock/seed: identical stdout and JSON files (transcript written) |
| cli.r6_studio_core_host_parity | Python | same realise command through both hosts: identical stdout and SMF; `--version --json` fields |
| cli.r6_ws_starts_without_qt_path | CMake script | both workspace executables start with Qt bin stripped from PATH |

The core.* tests run in the core-only presets too (the gate covers them; B6).

Traceability (acceptance scenario -> test -> evidence):

| Scenario | Test | Evidence |
|---|---|---|
| US1-1, US1-2 | core.r6_studio_envelope (also cli.r6_studio_core validates every envelope it sees) | ctest log |
| US1-3, US1-4, US1-6 | core.r6_studio_exit_codes | ctest log |
| US1-5 | core.r6_exit_table_unified | ctest log |
| US1-7, US1-8 | cli.r6_studio_core (stale base revision on a project; existing output), core.r6_studio_dry_run (existing output) | ctest log |
| US2-1, US2-2 | core.r6_studio_dry_run, cli.r6_studio_core (project file hashes) | ctest log |
| US2-3, US2-4 | cli.r6_studio_deterministic (invalid clock/seed included) | transcript `r6_studio_deterministic.txt` copied to `.autonomy/evidence/MG-662/` |
| US3-1, US3-3 | cli.r6_studio_core_host_parity | ctest log |
| US3-2 | core.r6_studio_core_host | ctest log |
| US3-4 | configure-time allowlist checks (FATAL_ERROR) | `.autonomy/evidence/MG-662/studio-core-link-check.txt` (configure output and link lists) |
| US4-1, US4-2 | cli.r6_ws_starts_without_qt_path | ctest log |

## Project Structure

### Documentation (this feature)

```text
specs/662-mg-662-studio-cli-core-command-family-json-envelope-exi/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/studio-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio_core.h, src/cli/studio_core.cpp, src/cli/studio_commands.cpp (info/snapshot/do rows), src/cli/studio_sources.cmake, src/cli/studio_core_host_main.cpp
src/cli_ws/studio_host.cpp, src/cli_ws/ws_cli.cpp (route + delegate), src/cli_ws/CMakeLists.txt
src/CMakeLists.txt
docs/cli/studio-cli.md, docs/cli/schema/studio-envelope.schema.json
tests/cli/studio/core/studio_core_check.cpp, tests/cli/studio/core/studio_cli_check.py,
tests/cli/studio/core/qt_path_test.cmake
```

**Structure Decision**: existing single-repository layout; new library next to the legacy CLI sources.

## Assumptions

- Verdict-bearing commands (`corpus census`, `validity metamorphic`, `toolsafety *`, `bench run`, `critique check` and
  the like) exit 0 when the check ran and put `outcome` (for example reproduced|diverged|unbindable) in the result; a
  shell script tests the JSON field, not the exit code.
- The actor is hostActor(Host::Cli), the person, as for `midigenesis_ws command`; request fields cannot claim another
  actor.
- Studio commands in the core-only build run through midigenesis_studio_core, the Qt-free host on a
  MemoryWorkspaceStore; it is the host E01 uses for its core-only arm. Commands that need the persistent SQLite store
  exit 7 there; the command table, envelope and exit codes are the same object in both hosts.
- Dry run (Clarification Q2) in `--input` mode is the MemoryWorkspaceStore itself (the input file is only read). For a
  persistent project the SQLite store cannot be copied into a MemoryWorkspaceStore without a full record copier, so the
  in-memory copy is realised as a byte copy of the committed database and journal in a scratch folder outside the
  project (an earlier draft used a read-only SQLite snapshot, but read-only connections update the -shm index file);
  the observable contract (nothing persisted, project bytes identical, proposed result and content hash, same exit
  code) is unchanged. Reversible: a record copier can replace the scratch copy later.
- `--clock` takes the exact form `YYYY-MM-DDTHH:MM:SS(.mmm)Z` (workspace UTC syntax); `--seed` is 0..2^64-1.
- The host main is named studio_core_host_main.cpp as the prompt fixes; studio_sources.cmake excludes it from the
  library glob explicitly.
- The PATH test treats any PATH entry that holds Qt6Core.dll as a Qt bin folder and removes it, and unsets
  QT_PLUGIN_PATH.
- Fixture: tests/fixtures/mgl/valid/reference_plan.json (MGL plan, read through the legacy import path).
- Deliverables: docs/cli/studio-cli.md. Evidence: cli.r6_studio_deterministic transcript,
  .autonomy/evidence/MG-662/studio-core-link-check.txt.

## Known issues

- LOW (implement): the dry-run byte copy relies on lock probes before and after copying; a writer that starts and
  finishes entirely between the two probes could make the copy torn. The project itself is never changed; the dry-run
  result could then fail to open (exit 3/5). A record-level copier can replace the copy later.
- LOW (analyze U1): no performance target is gated; studio commands on the fixture are expected to take well under 2 s.

## Complexity Tracking

No constitution violations.
