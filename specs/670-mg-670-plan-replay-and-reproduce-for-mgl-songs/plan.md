# Implementation Plan: Plan replay and reproduce for MGL songs

**Branch**: `feat/mg-690-branch-commands` (slot-2 group branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/670-mg-670-plan-replay-and-reproduce-for-mgl-songs/spec.md`

## Summary

A Qt-free replay API in mg_core (`include/midigenesis/mgl/replay.h`, `src/mgl/replay.cpp`) loads MGL source
(`mgl::loadPlanSource`), compiles it with the seed (`mgl::compile`) and exports SMF version 3
(`midi::compositionToSmf` + `midi::writeSmf`), exactly the steps of `midigenesis mgl compile --out`; it hashes the
file and each MTrk chunk and compares per-track hashes with a recorded SMF. The studio command `reproduce`
(`src/cli/studio_reproduce.cpp`, R6-061 family) replays a plan file or the stored plan of a workspace revision and
reports the verdict in `result.outcome`; the read-only MCP tool `plan.replay` (`src/mcp/mgl_tools.cpp`) returns the
same report for source text. The legacy `midigenesis reproduce` is untouched.

## Technical Context

**Language/Version**: C++20 (MSVC, installed default toolset), CMake presets, Ninja + sccache for slot builds

**Primary Dependencies**: mg_core (mgl load/compile, midi SMF export, build provenance, workspace plan view and
revision provenance), mg_studio_cli (R6-061 command core, MG-684 catalog), mg_mcp (tool registry)

**Storage**: none new; reads the workspace through the service (SQLite via `midigenesis_ws`, MemoryWorkspaceStore for
`--input`)

**Testing**: CTest; `cli.r6_studio_reproduce_mgl` (Qt test: real `midigenesis mgl compile` records, `midigenesis_ws
studio reproduce` in process and as two fresh processes, a workspace imported with `midigenesis_ws import`);
`mcp.r6_plan_replay` (Qt-free check program in mg_core_tests linking mg_mcp: the tool through `tools/call`, compared
with the core API, plus the per-track comparison and build-match units)

**Target Platform**: Windows x64 native

**Project Type**: CLI command + MCP tool over a library

**Performance Goals**: each test well under its timeout (600 s)

**Constraints**: Qt-free core API with no I/O; offline; no new exit code; legacy reproduce unchanged

**Scale/Scope**: 1 core file, 1 handler file, 1 MCP tool, 2 tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass |
| II Local-first, offline, deterministic core | Pass: the replay is the deterministic compile + export; no provider; core API Qt-free without I/O |
| III Modular engines, safe integrations | Pass: reuses the compiler and the SMF writer; MCP tool read-only with no path arguments |
| IV Verified MIDI correctness | Pass: hashes the bytes of the shipped SMF writer (export version 3) |
| V Test-first, evidence-backed | Pass: named tests; evidence `.autonomy/evidence/MG-670/` |
| VI Honest quality | Pass: a reproduction verdict only, no musical claim; a different build is labelled |
| VII Provenance, privacy, license | Pass: R6-003 build provenance in the report; file names only |

Post-design re-check: unchanged (Pass).

## Design

### Core API (contract: [contracts/replay.md](contracts/replay.md))

`mgl::replayPlan(source, seed)` -> `{diagnostics, planSha256, seed, smf bytes, smfSha256, tracks[{index, name, sha256,
bytes}]}`; `mgl::smfTrackHashes(bytes)` (per MTrk chunk: name from the first track-name meta event, else empty);
`mgl::compareTracks(recorded, replayed)` -> mismatches `{index, name, recorded, replayed, kind}` (kinds differs,
missing, extra); `mgl::buildMatch(recorded fields, current)` -> same | different | unknown.

### Studio command `reproduce`

- File mode: `--mgl FILE` (<= 1 MiB; `studio.usage.mgl` / `studio.io.mgl`), `--seed` (default 1). Song optional.
- Workspace mode (no `--mgl`): head of `--branch` or `--revision`; `ws::planViewOf` must be attached
  (`studio.usage.plan` otherwise); seed = score metadata `mgl.seed` unless `--seed`; recorded = SMF of the stored score;
  recorded build = `ws::revisionProvenance` of the revision.
- Expectations: `--recorded FILE.mid` (`studio.io.recorded` 3; not an SMF `studio.parse.recorded` 4; compared per
  track) and `--expect-sha256 H` (64 hex, `studio.usage.expect_sha256` 2).
- Outcome (catalog outcomes): `reproduced`, `not_reproduced`, `not_compared`; exit 0.
- Invalid plan: `studio.parse.mgl` 4 / `studio.validation.mgl` 5 with diagnostics as `result`.

### MCP tool `plan.replay`

Input `{source (<= 262144 chars), seed (integer >= 0, default 1), expect_sha256 (optional)}`; output `{ok, plan_sha256,
seed, smf_sha256, tracks, outcome, diagnostics}`; side effect read_only, capability `mgl.read`; MCP catalog and
interop fixture regenerated.

## Test mapping and evidence

| Scenario | Test |
|---|---|
| US1 sc.1-2, 5 (reproduce vs recorded file and hash) | cli.r6_studio_reproduce_mgl (main-01..03, seed 20261203) |
| US1 sc.3 (planted mismatch per track) | cli.r6_studio_reproduce_mgl; mcp.r6_plan_replay (compareTracks units) |
| US1 sc.4 (two fresh processes, byte-identical) | cli.r6_studio_reproduce_mgl |
| US1 sc.6, edge cases (invalid plan, bad recorded, bad hash) | cli.r6_studio_reproduce_mgl |
| US2 sc.1-2 (stored plan, no plan) | cli.r6_studio_reproduce_mgl (imported workspace) |
| US2 sc.3 (different build labelled) | mcp.r6_plan_replay (buildMatch units with a planted provenance) |
| US3 (MCP tool) | mcp.r6_plan_replay |

Evidence: `.autonomy/evidence/MG-670/` (the cli.r6_studio_reproduce_mgl report written to
`MG_R6_STUDIO_REPRODUCE_REPORT`, logs, revision).

## Project Structure

```text
include/midigenesis/mgl/replay.h, src/mgl/replay.cpp     # core replay API (new)
src/cli/studio_reproduce.cpp                             # studio command (new)
src/cli/studio_core.h|.cpp, src/cli/studio_commands.cpp  # option forwarding, registration
src/mcp/mgl_tools.cpp                                    # plan.replay
tests/cli/studio/reproduce/test_r6_studio_reproduce.cpp  # cli.r6_studio_reproduce_mgl
tests/cli/studio/reproduce/plan_replay_mcp_check.cpp     # mcp.r6_plan_replay
docs/mcp/tool-catalog.md, tests/fixtures/mcp/interop/tools.catalog.txt, docs/lab/reference/cli/command-catalog.md
```

## Assumptions

- The SMF bytes of `midigenesis mgl compile --out` are the recorded output; the replay uses the same compile and
  export calls, so equal bytes on the same build are expected by construction and checked by the test.
- A stored plan compiled over locked material (a base) is replayed without the base; a difference is then reported as
  `not_reproduced` like any other.
- The MG-286 accepted plans are local evidence; tests use R6-004 songs and workspace fixtures.

## Known issues

- LOW (analyze C1): FR-010 (offline) has no dedicated test; the replay calls no provider and prints file names and hashes only.
- LOW (analyze C2): FR-008 (legacy `midigenesis reproduce` unchanged) is covered by its existing tests; this feature does not edit src/cli/main.cpp.
