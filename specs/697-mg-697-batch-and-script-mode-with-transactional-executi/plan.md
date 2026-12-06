# Implementation Plan: Batch and script mode with transactional execution and transcript

**Branch**: `feat/mg-696-819-headless-flows` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/697-mg-697-batch-and-script-mode-with-transactional-executi/spec.md`

## Summary

Two studio commands join the R6-061 command family: `studio run --script FILE --transcript FILE [--atomic]
[--continue-on-error]` executes a JSON-lines script of `mg.studio.cli/1` request envelopes against the opened song, and
`studio replay --transcript FILE` re-executes a transcript and reports per-line identity. Each line runs through the
same parameter validation, base-revision check and handler as a direct `studio <command>` call (one shared
`executeRequest` in the command core). `--atomic` runs the lines on a new draft branch and fast-forwards the target with
ONE restore commit (the R6-068 `revision restore` path, `ws::restoreVersion` on a person's DocumentBridge) only when
every line succeeded and the target head is still the one read at the start. The transcript (JSON lines: header, line
records, summary) is written like every studio output. A helper-process kill census on real SQLite workspaces proves
all-or-nothing under TerminateProcess.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets, Ninja + sccache for slot builds)

**Primary Dependencies**: mg_studio_cli (R6-061 command core, MG-684 catalog), mg_core workspace service (branches,
DocumentBridge, revision restore, verifyGraph), build provenance (MG-645), sha256 helper

**Storage**: song workspace store: SQLite through the persistent `midigenesis_ws` studio host; MemoryWorkspaceStore for
`--input` and for the core tests

**Testing**: CTest. `core.r6_studio_script_atomic`, `core.r6_studio_script_refs` (Qt-free check program in
mg_core_tests, in-process `studio::run` with a test Host whose project store is one shared MemoryWorkspaceStore);
`cli.r6_studio_script`, `cli.r6_studio_replay` (CMake script driving `midigenesis_ws` / `midigenesis_studio_core`
executables on temporary project folders and `--input` fixtures; transcript schema check with the in-repo schema
checker); `cli.r6_studio_script_kill_census` (Qt-linked test program: helper child processes opening the real
SqliteWorkspaceStore, killed by `TerminateProcess` at seeded line boundaries and at seeded statements of the final
commit's write transaction via the existing test-only statement hook; parent reopens and checks)

**Target Platform**: Windows x64 native

**Project Type**: CLI command family over a library

**Performance Goals**: kill census of 24 scripts finishes under its 1800 s test timeout (RUN_SERIAL)

**Constraints**: Qt-free command logic; offline, no provider, no process launches in the product code; no SQL in
handlers; no new transaction mechanism (FR-014); refusals before the first line write nothing

**Scale/Scope**: 2 commands, 1 schema, 5 tests, 24 authored census scripts

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets only |
| II Local-first, offline, deterministic core | Pass: no provider or network; `--seed/--clock` determinism of R6-061 recorded in the transcript and required by replay |
| III Modular engines, safe integrations | Pass: no new integration; provider lines refused unless mock/replay (none exist yet) |
| IV Verified MIDI correctness | Not affected |
| V Test-first, evidence-backed | Pass: five named tests written before the handlers; evidence under `.autonomy/evidence/MG-697/` |
| VI Honest quality | Pass: no musical claim; the census is a verification check, never claim support |
| VII Provenance, privacy, license | Pass: transcript holds hashes, requests and build identity only; no paths of the user, no credentials |
| Studio 2.0 durable composition | Pass: single workspace service; atomic validated commits; stale refusal; draft branch kept; nothing promoted |

Post-design re-check: unchanged (Pass).

## Design

### Commands (contract: [contracts/studio-script.md](contracts/studio-script.md))

| Command | Side effect | Notes |
|---|---|---|
| `run --script S --transcript T [--atomic] [--continue-on-error] [--branch B] [--overwrite]` | write | `writes` true; opens the project with the lock |
| `replay --transcript T [--branch B]` | read | `--project` needs `--dry-run`; `--input` runs in memory |

### Core changes (src/cli/studio_core.*, localized)

- `executeRequest(registry, service, request, LineOptions)` -> response envelope Json: validates params against the
  catalog schema, checks the base revision against the head of the line's branch, runs the handler, fills revision and
  content hash, maps the error code to its exit code. Declared in `studio_core.h`; `run()` keeps its own path (no
  behaviour change); the script command calls `executeRequest` per line.
- `run()`: `atomic` and `continue-on-error` join the value-less flags; `script` and `transcript` are forwarded into
  params (`continue_on_error`, `atomic` booleans).
- Error codes reuse the existing studio families (exit code from the family): `studio.parse.script` 4,
  `studio.usage.nested_script|script_ref|script_branch|script_size|replay_pins|replay_project` 2,
  `studio.consent.script_provider` 8, `studio.parse.transcript` 4; one new exact code `studio.replay.start` 7 is added
  to the studio error table and `exitCodeFor`.

### Script execution (src/cli/studio_script.cpp)

1. Read the script (<= 4 MiB, <= 10 000 lines), parse every line, check command known, not `run`/`replay`, consent
   and budget needs (catalog `needsConsent`/`needsBudget` with provider not `mock`/`replay` -> refuse, exit 8).
2. Check the transcript output (writeOutput checks in dry-run form) before any line.
3. Atomic: read the target head (revision R0, content hash H0); create draft `script-<12 hex>` (suffix `-2`.. on
   collision) of kind Draft from R0; every line's `params.branch` must be absent or equal the target and is set to the
   draft when the command's params schema has a `branch` property.
4. Per line: resolve `$ref` (exact single-key object `{"$ref": "N.path"}`, N earlier and ok, dotted path into the
   response envelope; arrays by index), run `executeRequest`, record the line record.
5. Atomic and all ok: if the draft head differs from R0, check the target head is still R0 (else `ws.service.stale`)
   and commit once with `restoreVersion` on the target's DocumentBridge, reason `script <sha12> (studio run --atomic)`.
6. Emit result `{outcome: committed|unchanged|failed|completed, lines, ok, failed, first_failed, draft, commit,
   transcript}`; on failure the first failing line's error with the result beside it.
7. Transcript bytes: header, line records, summary (canonical JSON, one per line), written via `writeOutput` (format
   `jsonl`).

### Replay

Read the transcript, check schema id; compare `--seed`/`--clock` with the header (else `studio.usage.replay_pins`); compare
the target head content hash with the header start (else `studio.replay.start`); re-run the recorded requests with the
recorded flags through the same executor (no transcript written); per line compare exit, result sha256 and content
hash; result `{outcome: identical|differs, lines, identical, identity_rate, differing: [{line, fields}], build_match}`.

### Kill census (tests/cli/studio/script/kill_census.cpp)

One test program with two modes. Child mode: opens the project's SqliteWorkspaceStore through a test Host, installs a
statement hook that calls `TerminateProcess` at statement k of the write transaction that follows the script's commit
probe, or a line probe (test-only hook `setScriptProbeForTest`) that kills at a line boundary; then calls
`studio::run`. Parent mode: for each of the 24 songs (tests/fixtures/r6/main/songs) creates a workspace by import,
runs the reference script (records committed hash H*), then seeded variants: atomic kill at each line boundary,
atomic kill at 2 seeded statements of the commit transaction, atomic planted failing line at 2 seeded positions,
per-line kill at an inner boundary; after each it reopens the workspace, runs `verifyGraph(true)`, checks the target
head is the start or H*, that every earlier version is present, and after an atomic kill re-runs the script to
completion and compares with H*. Counts printed; fails on any violation or when no per-line partial state is seen.

### Files

- `src/cli/studio_script.cpp` (new), `src/cli/studio_core.h/.cpp` (executeRequest, flags, codes),
  `src/cli/studio_commands.cpp` (register)
- `docs/cli/schema/studio-script.schema.json` (script line and transcript records)
- `tests/cli/studio/script/` (core check, CMake cli tests, kill census, 24 authored scripts and ops files)
- `tests/cli/CMakeLists.txt`, `tests/cli/studio/audit/coverage-map.json`, regenerated
  `docs/lab/reference/cli/command-catalog.md` and studio action audit

## Project Structure

```text
src/cli/studio_script.cpp
docs/cli/schema/studio-script.schema.json
tests/cli/studio/script/
  studio_script_core_check.cpp      # core.r6_studio_script_atomic, core.r6_studio_script_refs
  studio_script_cli.cmake           # cli.r6_studio_script, cli.r6_studio_replay
  kill_census.cpp                   # cli.r6_studio_script_kill_census
  census/main-NN.jsonl, census/ops/*.json
```

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Test-only line probe hook in the script runner | the census must kill exactly at line boundaries | wall-clock kills land at random points and cannot be counted per boundary |
