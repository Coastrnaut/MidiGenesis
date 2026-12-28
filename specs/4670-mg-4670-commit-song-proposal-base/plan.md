# Implementation Plan: MCP commit_song refuses a proposal prepared on an older version of the song

**Branch**: `spec/high-4670-4688` (MG-4670) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4670-mg-4670-commit-song-proposal-base/spec.md`.

## Summary

`WorkspaceSessions::commitSong` compares the proposal's recorded base (`SongProposal::baseToken`) with the song's current
head token before building the change request. A mismatch returns `ws.service.stale` with a message naming both tokens;
nothing is written and the proposal stays in the session. A proposal on the head commits exactly as today. The studio's
accept paths already compare the proposal's own base and are kept as regressions only.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: `mg_mcp` (Qt-free) over the Qt-free workspace service (`src/workspace`)

**Storage**: none new. MCP session songs live in an in-memory workspace store (`src/mcp/workspace.cpp:522`).

**Testing**: CTest. `core.mcp_session_song_mg3757` (`tests/core_standalone/mcp_session_song_check.cpp`, registered at
`tests/workspace_bridges.cmake:118-122`) gains the new-head cases. Studio regression: `mg_studio_tests
test_composer_session staleApprovalAndUndo` (`tests/gui/test_composer_session.cpp:265`), offscreen.

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core and MCP library

**Performance Goals**: one string compare and one head read per commit; no measurable change.

**Constraints**: mg_core and mg_mcp stay Qt-free; the MCP tool catalogue and schemas are unchanged; the new message text
waits for the owner's wording; Windows outputs unchanged except this refusal.

**Scale/Scope**: 1 source file (`src/mcp/workspace.cpp`), 1 test file; no CMake change.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ only | pass |
| II Local-first, deterministic core | no network; pure compare in the Qt-free MCP layer | pass |
| III Safe optional integrations | MCP tool contract keeps its inputs and answer shape | pass |
| IV Verified MIDI correctness | an accepted change is never silently undone | pass |
| V Proportionate verification | one planted fault per FR, each turning a named test red | pass |
| VI Honest quality | a refused change is reported, never stored half-way | pass |
| VII Provenance and privacy | messages carry revision tokens only, no song content | pass |
| Studio 2.0 (stale revision refusal, atomic commits) | stale refusal extended to the proposal's own base | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001**: in `commitSong` (`src/mcp/workspace.cpp:606-630`), after the proposal lookup (`:615-616`) and before the
  `ChangeRequest` is built (`:617`), read the head with `song.service->snapshot(kSongBranch)` and compare
  `p->second.baseToken` with `head->token.str()`. On mismatch return `Error{"ws.service.stale", ...}`. The role
  restriction check (`:612-613`) stays first.
- **FR-002**: message (owner wording, draft): "proposal <id> was prepared on <base> but the song is at <head>; prepare
  the change again with workspace.revise_song; nothing was stored".
- **FR-003**: return before `song.proposals.erase(p)` (`:625`), so the proposal is kept.
- **FR-004**: no change on the matching path; the caller's `base_revision` still goes to the service check (`:619`).
- **FR-005**: no studio change. Regression test named above.

## Planted faults

| FR | Plant | Test that turns red |
|---|---|---|
| FR-001 | delete the new comparison | new-head case in `mcp_session_song_check` (B stored, A's change gone) |
| FR-002 | drop the base token from the message | message check in the same test |
| FR-003 | erase the proposal before returning the refusal | repeat-commit case expects `ws.service.stale`, gets `mcp.workspace.unknown_proposal` |
| FR-004 | compare against the song's first revision instead of the head | on-head commit C refused |
| FR-005 | (regression) skip the stale check in `approveRow` | `test_composer_session staleApprovalAndUndo` |

## Project Structure

```text
specs/4670-mg-4670-commit-song-proposal-base/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/commit-song-refusal.md
├── checklists/
└── tasks.md            (speckit-tasks)

src/mcp/workspace.cpp                              (commitSong)
tests/core_standalone/mcp_session_song_check.cpp   (new-head cases)
```

**Structure Decision**: a single-function fix in the MCP layer; the service keeps its one stale rule.

## Complexity Tracking

None.
