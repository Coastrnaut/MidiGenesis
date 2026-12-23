# Implementation Plan: A re-render that differs from the saved notes is reported and kept apart until accepted (MG-3372)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Before a `--regenerate` (MG-3361) commits, compare its SMF with the newest earlier take of the same plan hash and
seed. A difference refuses the run (`studio.song.drift`, exit 7) with a `drift` record printed beside the error, and
nothing is written; `--accept-drift` saves the take as `re_render` with `drift_accepted`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_studio_cli (src/cli/studio/studio_song.cpp, studio_core.cpp); `mgl::firstEventDifference`
(include/midigenesis/mgl/replay.h, MG-2609); Qt-free
**Storage**: the draft branch revisions and the flow record's `takes` (MG-3361)
**Testing**: CTest; new Qt-free program tests/cli/studio/song/take_drift_check.cpp with in-memory stores
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: studio CLI and its MCP tool
**Constraints**: no provider call; nothing written on refusal; MIDI bytes of existing flows unchanged
**Scale/Scope**: about 2 h

## Constitution Check

- Qt-free: pass. Single workspace service, atomic commits: the refusal happens before `ws::compilePlan` commits. Pass.
- Offline, no resend: the regenerate never contacts a provider (MG-3361). Pass.
- Golden: the command catalog golden changes (option, error code); MIDI unchanged.

## Design

| Piece | File | Change |
|------|------|--------|
| Compile without commit | src/cli/studio/studio_song.cpp, regenerate branch (MG-3361) | compile the stored plan to an SMF first with `mgl::replayPlan` at the seed and the stored compile settings, as `ws::replayHistory` does (src/workspace/history_replay.cpp `replayOne`); the commit through `ws::compilePlan` follows only when there is no drift or it is accepted |
| Compared take | same | head edited since the newest take (head revision ≠ that take's `revision`): the head, reason "edited since take N", at any seed; else the newest earlier take with equal `plan_sha256` and `seed`; its revision's SMF (`midi::writeSmf(compositionToSmf(score, V3))`); revision gone: compare `midi_sha256` only, reason "saved notes not kept" |
| Drift record | same | {compared_take, first_difference {track, track_name, event, recorded {tick, event}, replayed {tick, event}} from `mgl::firstEventDifference`, build_from/build_to when they differ, reason?} |
| Refusal | same | `inv.errorResult = {drift}`; `Result::fail("studio.song.drift", "re-render differs ...")`; no revision, no take, no flow-record write |
| Accept | same | `--accept-drift` (needs `--regenerate`, else `studio.usage.regenerate`): commit; take `re_render`, `drift_accepted: true`, `drift` |
| Exit table | src/cli/studio/studio_core.cpp `exitCodeFor` and `studioErrorCodes` | `studio.song.drift` → kExitRefused (7) |
| Schemas | studio_song.cpp params and output | `accept_drift` (boolean); take gains `drift_accepted`, `drift` |
| Test switch | src/cli/studio/studio_core.h `Host` | trailing `std::function<void(Composition&)> regenerateEngineChange` (no product host sets it), applied to the regenerated score before the compare, standing in for an engine change |
| Golden | tests/resources/generated/reference/cli/command-catalog.md | regenerated |

Equality check: the SMF compared is the same V3 writing the head snapshot uses, so a replay that MG-3361 labels
`replay` with equal MIDI never reports drift (FR-005).

## Tests

`cli.studio_song.take_drift` (tests/cli/studio/song/take_drift_check.cpp, registered in tests/core/CMakeLists.txt beside
`studio_song_best_of_n_check`): cases `engine_change` (take 1 at seed 1; the test host's `regenerateEngineChange` raises the
velocity of the first note of the first part by 1; regenerate at seed 1: exit 7, drift with first event equal to `mgl::firstEventDifference` of the two
files, head and takes unchanged), `accept` (same with `--accept-drift`: one take, `drift_accepted`), `identical`
(no drift key), `other_seed` (seed 2: no drift), `not_kept` (take 1's `revision` in the stored flow record set to an unknown id, with the
engine change on: hash-only drift, `first_difference` null, reason "saved notes not kept"), `usage` (`--accept-drift` without `--regenerate`), `edited` (a note edit committed on the draft branch after take 1,
then a regenerate at seed 2: exit 7, reason "edited since take 1", head unchanged).

CTest regex: `^(cli\.studio_song\..*|core\.r6_studio_song_.*|core\.studio_song_.*|backlog\.mg_2609\..*|cli\.r6_studio_song|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`

Planted faults: "commit before compare" (the drift fixture's head changes), "drift on identical" (the identical case
gets a drift key), "another first event" (the named event differs from `mgl::firstEventDifference`).

## Complexity Tracking

About 2 h; depends on MG-3361. The studio window view of drift is a split for the studio window slot.
