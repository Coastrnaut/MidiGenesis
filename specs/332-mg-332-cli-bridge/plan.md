# Implementation Plan: MG-332 CLI bridge

**Branch**: `worktree-agent-a54e08f268e5d07b4` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/332-mg-332-cli-bridge/spec.md`

## Summary

Add a separate workspace-enabled command-line program `midigenesis_ws` (and, P3, a workspace-enabled local stdio MCP
host `midigenesis_ws_mcp`) instead of linking storage into the legacy Qt-free `midigenesis` and `midigenesis_mcp`.
The program logic lives in a small static library `mg_ws_cli` (src/cli_ws/) with one entry point
`int mg::wscli::run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, std::istream& in)`, so
tests drive it in-process and through the real executable. It reaches the workspace only through
`SqliteWorkspaceStore` / `openWorkspaceDirectory` (MG-323/MG-325), `WorkspaceService` (MG-322) and the shared command
contract `executeCommand(..., hostActor(Host::Cli))`. Inspect, validate and export open the database read-only without
the project lock; write commands take the lock and refuse with the holder diagnosis when it is held. Exports are
derivatives written by temporary-sibling-then-rename outside the workspace directory.

## Technical Context

**Language/Version**: C++20, MSVC 19.4x (/W4 /WX), CMake presets `windows-msvc`, `windows-msvc-core`

**Primary Dependencies**: `mg_core` (workspace contracts, project/SMF I/O), `mg_workspace_qt` (Qt 6 Core + Sql:
SQLite adapter and project lock), `mg_mcp` (MCP host only). No Qt Widgets, Network, provider code.

**Storage**: song workspace directory (`workspace.sqlite`, `workspace.lock`) through the adapter only

**Testing**: QtTest `test_ws_cli` (in-process `run`, legacy loader oracle, score-hash equality, byte-identical
database/lock checks, damaged copy); Python process test `tests/scripts/ws_cli_check.py` (real executables,
`workspace_lock_holder` as the other session, exit codes, JSON shape, legacy CLI help unchanged); existing
`cli.*`, `mcp.*`, `workspace.*` tests unchanged; `governance.workspace_access` extended to scan `src/cli_ws`.

**Target Platform**: Windows 10/11 x64

**Project Type**: native CLI programs over an existing library

**Performance Goals**: info/history/validate/export on a 100-version workspace in under 2 s on the dev host (not a
gate; informational)

**Constraints**: offline (no sockets); no Qt in `mg_core`, `midigenesis`, `midigenesis_mcp`, `mg_mcp`; requests
<= 1 MiB; history limit 1..1000; no user-profile paths printed except user-supplied ones

**Scale/Scope**: 6 subcommands + `command` + MCP host; about 700 lines of C++

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake targets only |
| II Local-first, offline, deterministic core | Pass: core untouched except a pure `projectText` helper; programs open no sockets |
| III Modular engines | Pass: new targets with CMake link guards; legacy targets' guards unchanged |
| IV Verified MIDI correctness | Pass: MIDI export uses the existing `compositionToSmf`/`writeSmf` |
| V Test-first evidence | Pass: red log before implementation; targeted ctest logs |
| VI Honest quality | Pass: no performance claim beyond measured |
| VII Provenance/privacy/licence | Pass: no credentials or profile paths in output; MIT unchanged |
| Studio 2.0 durable composition | Pass: no second authority; all writes through `executeCommand`/service with Host::Cli |

## Project Structure

### Documentation (this feature)

```text
specs/332-mg-332-cli-bridge/
├── plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/ws-cli.md
└── checklists/requirements.md, cli-safety.md
```

### Source Code (repository root)

```text
include/midigenesis/core/project.h      # + projectText(const Composition&) (pure; saveProject uses it)
src/core/project.cpp
src/cli_ws/CMakeLists.txt               # mg_ws_cli, midigenesis_ws, midigenesis_ws_mcp + link guards
src/cli_ws/ws_cli.h / ws_cli.cpp        # run(): argument parsing, subcommands, exit codes
src/cli_ws/main.cpp                     # midigenesis_ws
src/cli_ws/mcp_main.cpp                 # midigenesis_ws_mcp (P3)
src/CMakeLists.txt                      # add_subdirectory(cli_ws) under MIDIGENESIS_BUILD_QT
tests/workspace_qt/test_ws_cli.cpp
tests/scripts/ws_cli_check.py
tests/workspace_cli.cmake               # registration
scripts/workspace_access_check.py       # + src/cli_ws scanned
docs/guides/workspace-cli.md            # user guide
```

**Structure Decision**: a new `src/cli_ws` directory built only with Qt (ADR R3-0001: workspace-enabled CLI/MCP are
separate targets). The legacy CLI and MCP sources are not edited.

## Thread and transaction boundaries

Single-threaded programs: the store is opened on the main thread (adapter thread affinity). Each read subcommand uses
one `StoreReader` snapshot per service call; writes go through `WorkspaceService::commit` etc. (one `BEGIN IMMEDIATE`
each). The project lock is acquired before the writable open and released at exit (`ProjectLock::release`).

## Fixture / oracle

- Fixture: workspaces built in a temporary directory by the test through the service (two versions on main, one draft).
- Oracle 1: legacy `loadProject` + `contentHash(BlobKind::Score, toJson(score).dump())` equals the revision's
  `scoreHash`.
- Oracle 2: SHA-256 of `workspace.sqlite` and `workspace.lock` before/after read commands.
- Oracle 3: a damaged copy (bytes overwritten in the middle of the file) must make `validate` exit 5.
- Oracle 4 (process): `workspace_lock_holder` holds the lock; writes exit 7 with "in use"; reads exit 0.

## Complexity Tracking

None: no constitution violations.
