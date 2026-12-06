# Implementation Plan: Edit-op and lock commands

**Branch**: `feat/mg-690-branch-commands` (slot-2 group branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/689-mg-689-edit-op-and-lock-commands/spec.md`

## Summary

Four studio commands (`edit apply`, `lock add`, `lock remove`, `lock list`) join the R6-061 studio command family
(`mg.studio.cli/1` envelope, one exit-code table, MG-684 catalog). `edit apply` turns each op of a JSON op file into
the piano roll's own `roll::NoteEdit` (Qt-free src/pianoroll/edit.cpp, quantize from src/pianoroll/snap.cpp), applies
them in file order with `roll::applyEdit` to one working copy of the head score, and commits the result as one version
through the service (`ws::envelopeWithScore` + `ws::gestureKind`, the document bridge's own envelope rule) against
`--base-revision`. Lock commands edit the lock flags of the head score (track, section, note, chord) or its region locks
(`arrange::addRegionLock` / `removeRegionLock`, MG-443) and commit one `lock_change` version. Every commit is made as the
non-interactive person (`Actor::cli(--allow-lock-override)`), so the service applies its lock, stale-revision and
lock-override checks.

## Technical Context

**Language/Version**: C++20 (MSVC, installed default toolset), CMake presets, Ninja + sccache for slot builds

**Primary Dependencies**: mg_core (piano-roll edit and quantize, region locks, workspace service and document bridge
envelope rules, MCP schema validator), mg_studio_cli (R6-061 command core, MG-684 catalog)

**Storage**: song workspace store (SQLite through `midigenesis_ws`; MemoryWorkspaceStore for `--input`,
`midigenesis_studio_core` and the core tests)

**Testing**: CTest; `core.r6_studio_edit_ops` and `core.r6_studio_locks` (Qt-free check program in mg_core_tests on
MemoryWorkspaceStore); `cli.r6_studio_edit` (Qt test: `midigenesis_ws studio edit|lock ...` in process on temporary
project directories, an R6-004 song imported through `midigenesis_ws import`, and the real executable for a refusal)

**Target Platform**: Windows x64 native

**Project Type**: CLI command family over a library

**Performance Goals**: each test well under its timeout (300 s core, 600 s cli)

**Constraints**: Qt-free command logic; offline, no provider; no new exit code; no SQL; refusals write nothing;
at most 512 ops per file; op file at most 1 MiB

**Scale/Scope**: 4 commands, 1 handler file, 1 schema file, 3 tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets only |
| II Local-first, offline, deterministic core | Pass: no provider or network; edits are deterministic; command logic Qt-free |
| III Modular engines, safe integrations | Pass: reuses the piano roll's edit rules and the region-lock module; no second edit engine |
| IV Verified MIDI correctness | Not affected (no export change) |
| V Test-first, evidence-backed | Pass: named tests before handlers; evidence under `.autonomy/evidence/MG-689/` |
| VI Honest quality | Pass: no musical quality claim |
| VII Provenance, privacy, license | Pass: op file reported by name and sha256 only; no paths or credentials |
| Studio 2.0 durable composition | Pass: one service, atomic validated commit, lock checks, stale refusal, only the person changes locks, lock removal needs the override |

Post-design re-check: unchanged (Pass).

## Design

### Commands (contract: [contracts/studio-edit.md](contracts/studio-edit.md))

- `edit apply --ops FILE [--branch B] --base-revision REV` (write): read (<= 1 MiB; `studio.usage.ops`,
  `studio.io.ops`), parse (`studio.parse.ops`, 4), bound (> 512 or 0 ops: `studio.validation.ops`, 5), schema
  (`mcp::validate` against the embedded op schema, equal to docs/cli/schema/edit-ops.schema.json; 5 with the op index),
  then per op build the `NoteEdit` on the working copy and `roll::applyEdit` with an all-tracks multi-track scope.
  Piano-roll lock refusals (`pianoroll.track_locked`, `pianoroll.note_locked`) map to `ws.service.locked` (7, op index
  and lock named); other piano-roll refusals to `studio.validation.ops` (5). Commit: `ws::envelopeWithScore(head,
  edited, label)`, kind `ws::gestureKind`, `service.commit` as `Actor::cli(override)` with the head token; the service
  refuses section and region lock violations (`ws.service.locked`, lock named) and a moved head (`ws.service.stale`).
  Label: `edit apply --ops <file> (studio cli)`.
- `lock list [--revision ID] [--branch B]` (read).
- `lock add|remove --kind track|section|region|note|chord ... --base-revision REV` (write): edit the head score's lock
  flags or region locks; refusals `studio.validation.lock` (5); commit kind `lock_change`. Removal without
  `--allow-lock-override` is refused by the service (`ws.service.lock_override_required`, 7).

### Op to piano-roll edit

| op | fields | NoteEdit |
|---|---|---|
| add | track, start, duration, pitch, velocity (default 100) | Create, one NewNote |
| remove | notes | Delete |
| modify | note + any of start, duration, pitch, velocity | Timing (start/duration), then Move (pitch delta), then VelocityValues; each only when the value differs; none differs -> refused |
| move | notes, delta_ticks, delta_pitch | Move |
| quantize | notes, division (1..64 power of two, default 16), strength (1..100, default 100), ends (default false) | quantizePreview + quantizeEdit (Timing); nothing moves -> refused |
| transpose | notes, semitones | Move (pitch only) |

Targets carry their owning track from the working copy. Changed ids: compare head and edited score by note id
(added, removed, modified when any field differs).

### Exit mappings (no new exit code)

`studio.parse.ops` 4, `studio.validation.ops` 5, `studio.validation.lock` 5, `studio.usage.ops` 2, `studio.io.ops` 3
(existing prefixes); `ws.service.locked`, `ws.service.stale`, `ws.service.lock_override_required` 7 (existing).

### Studio core touch points

- Option forwarding: `ops`, `track`, `tracks`, `notes`, `chord`, `lock` (values) and `start-bar` -> `start_bar`,
  `end-bar` -> `end_bar`.
- `addEditCommands(Registry&)` declared in studio_core.h and called from `addBuiltinCommands`.
- Catalog page regenerated.

## Test mapping and evidence

| Scenario | Test |
|---|---|
| US1 sc.1-2 (each op changes only its targets; changed ids) | core.r6_studio_edit_ops `eachOpOnlyTargets`, `mixedFile` |
| US1 sc.3 (locks: track, note, section, region) | core.r6_studio_edit_ops `lockedUnits` |
| US1 sc.4 (stale, missing base) | core.r6_studio_edit_ops `baseRevision` |
| US1 sc.5 (same version as the studio edit path) | core.r6_studio_edit_ops `equalsStudioPath`; cli.r6_studio_edit (real project directory) |
| US1 sc.6 (512 bound), sc.7 (dry run), edge files | core.r6_studio_edit_ops `boundsAndFiles`, `dryRun` |
| US2 sc.1-4 (lock add, remove, override, list, unknown) | core.r6_studio_locks |
| FR-010 catalog | core.r6_studio_catalog_* (existing) + catalog page regenerated |

Evidence: `.autonomy/evidence/MG-689/` (commands, exit codes, log sha256, revision, the cli.r6_studio_edit transcript
written to `MG_R6_STUDIO_EDIT_TRANSCRIPT`).

## Project Structure

```text
src/cli/studio_edit.cpp                           # handlers + op schema + catalog rows (new)
src/cli/studio_core.h|.cpp                        # option forwarding, addEditCommands decl
src/cli/studio_commands.cpp                       # addEditCommands(r)
docs/cli/schema/edit-ops.schema.json              # op file schema (new)
tests/cli/studio/edit/studio_edit_core_check.cpp  # core.r6_studio_edit_ops + core.r6_studio_locks (two modes)
tests/cli/studio/edit/test_r6_studio_edit.cpp     # cli.r6_studio_edit
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt
docs/lab/reference/cli/command-catalog.md         # regenerated
```

## Assumptions

- Who may lock? The person (CLI host, non-interactive); locks made here are the same records the studio shows.
- The studio edit path for FR-006 is the document bridge's `edit` of the score the same piano-roll edits produce
  (one gesture, the person); the CLI builds the same envelope (`envelopeWithScore`, `gestureKind`) and the same label.
- A bar region lock uses the MG-443 Range scope (bars, optional tracks, reason); the other kinds are the score's own
  lock flags.
- `--base-revision` is the family's flag (the plan text's `--base <revision>`).

## Known issues

- LOW (analyze C1): FR-012 (offline, privacy) has no dedicated test; the handlers call no provider and print only file names, ids and hashes.
- Fixed in analyze (MEDIUM U1): T001 now names the MG_R6_SONGS_DIR define the cli test needs for the R6-004 song.
