# Implementation Plan: MG-2464 Extends MG-361 Role context

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2464-mg-2464-extends-mg-361-role-context/spec.md`

## Summary

Three additions to the MG-361 role tool bridge, all Qt-free:

1. **Proposal lineage** (AC-1, US1): when the propose handler in `src/mcp/tools/role_tools.cpp` records a `StagedProposal`, it also records the call index (position of the call in `RoleToolRun::calls`) and the edited tracks, worked out with `ws::diffVersions(song, baseRevision, candidateRevision)` (`include/midigenesis/workspace/version_diff.h`): the union of `VersionDiff::tracks` and the `fromTrack`/`toTrack` of every `NoteChange`, sorted by track id, named from the candidate (or the base when removed). The session binding (`RoleToolSession::stage` in `src/orchestration/roles/role_tool_session.cpp`) records the same lineage from the proposed change's footprint tracks.
2. **Missing-operation report** (AC-1, US2): a new pure function reads a finished `ai::ToolLoopResult::log` (`include/midigenesis/ai/toolloop.h`, events with `executed == false` and note "unknown tool") and classifies each refused name against the in-app registry and the role's set: `not_in_role_set`, `inadmissible` or `unknown`. The report is attached to the run JSON per role. It never changes `orch::roleToolSets()`.
3. **Song binding** (AC-2, US3): `RoleToolRun` gains the bound workspace id (`Snapshot::workspace`, set in `buildRoleClientTools` from the main head). The propose handler refuses a call whose `base_revision` is not a revision of the bound song (`song.snapshotAt(base)` fails or names another workspace) with `mcp.roletools.song_mismatch`, before calling the registry. A test opens two song workspaces and checks song B's head token, branch list and candidate list are byte-identical after song-A runs.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux/macOS dev platforms)

**Primary Dependencies**: mg_core (orchestration, workspace), mg_mcp (tool registry, role tools); no Qt

**Storage**: song workspace store (existing); no new stored field. The lineage and report live in the run result; a stored run without them reads with `recorded: false`

**Testing**: CTest; scripted mock providers only (no provider call, no spend)

**Target Platform**: Windows x64 (record), Linux and macOS (dev)

**Project Type**: desktop app with a Qt-free core library and CLI/MCP

**Performance Goals**: one version diff per staged proposal (at most 4 per role step, `kMaxToolProposalsPerRole`); negligible

**Constraints**: mg_core Qt-free; role tools read/analyze/propose only, at most 20 per role (the table cap is 16); no provider calls; statistics-only scope names tracks only

**Scale/Scope**: at most 32 missing-operation names per role

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I Native toolchains**: no new toolchain or platform code. PASS
- **II Local-first, deterministic core**: pure functions over stored versions and loop logs; deterministic ordering (track id, then name). PASS
- **III Safe optional integrations**: no new provider path, no fallback, no switch; consent unchanged. PASS
- **IV MIDI correctness**: no SMF change; stored songs replay unchanged. PASS
- **V Proportionate verification**: three CTest tests with planted faults. PASS
- **VI Honest quality**: mocks never count as real-model evidence; no metric registry row, no CHART change. PASS
- **VII Provenance and privacy**: refused names are clipped and escaped; statistics-only scope names no notes. PASS

Post-design re-check: PASS (no new violations).

## Project Structure

### Documentation (this feature)

```text
specs/2464-mg-2464-extends-mg-361-role-context/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/role-tool-lineage.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mcp/role_tools.h            # StagedProposal gains lineage; RoleToolRun gains boundWorkspace; missingOperations()
src/mcp/tools/role_tools.cpp                     # propose handler: song check, lineage; report function; JSON
include/midigenesis/orchestration/role_tool_session.h   # Staged gains editedTracks
src/orchestration/roles/role_tool_session.cpp    # stage(): tracks from the footprint
tests/core_standalone/role_lineage_check.cpp     # new driver for backlog.r8_191.ac01 / ac02
tests/core/CMakeLists.txt                        # registers backlog.r8_191.ac01 and backlog.r8_191.ac02
```

**Structure Decision**: extend the existing MG-361 files; one new test driver next to `tests/core_standalone/role_tools_check.cpp`, linked to mg_mcp like `core.role_tools`.

## Complexity Tracking

No constitution violations.

## Notes

- New test names: `backlog.r8_191.ac01`, `backlog.r8_191.ac02`. Both are Qt-free core tests; if the gate's core filter drops them, add rows to `tests/governance/gate_core_step/core-step-dropped-tests.tsv`. New driver with PASS_REGULAR_EXPRESSION: add an entry to `tests/r6/end_user_paths/honesty-reasons.json`.
- New diagnostic `mcp.roletools.song_mismatch`; regenerate the interface index if it is indexed.
