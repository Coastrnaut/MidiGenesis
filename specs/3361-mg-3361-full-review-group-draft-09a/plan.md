# Implementation Plan: Each take of a song says whether it is a fresh draw, a selection, a replay or a re-render (MG-3361)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The studio song flow record gains `takes`. Each generate appends a take with its lineage kind. A new
`--regenerate` (with `--resume`, after generate) compiles the stored reviewed plan again at a seed, sends nothing,
and appends a `replay` or `re_render` take. `studio song status` lists takes and filters by `--lineage`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_studio_cli (src/cli/studio/studio_song.cpp), mg_core; Qt-free
**Storage**: the flow record (`studio.song` checkpoint draft on the draft branch); the draft branch revisions
**Testing**: CTest; new Qt-free program tests/cli/studio/song/take_lineage_check.cpp with in-memory stores
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: studio CLI and its MCP tool
**Performance Goals**: none new
**Constraints**: no provider call on regenerate; MIDI bytes of existing flows unchanged; offline tests only
**Scale/Scope**: about 3 h (at the limit; split named below)

## Constitution Check

- Qt-free core and studio CLI code: pass. Offline default, no resend: regenerate contacts no provider. Pass.
- Single workspace service: each take is an atomic commit on the draft branch through `ws::compilePlan`. Pass.
- Golden hashes: MIDI unchanged; the command catalog golden changes (new option, schema keys) and is regenerated.

## Design

| Piece | File | Change |
|------|------|--------|
| Take record | src/cli/studio/studio_song.cpp | helper `appendTake(rec, take)`; take = {n, lineage, plan_sha256, seed, build {version, exe_sha256}, midi_sha256, revision, attempts?, replay_of?, seed_from/seed_to?, build_from/build_to?} |
| First take | generate block (~779-807) | after `compilePlan` and the head snapshot: lineage `selection` when attemptCount > 1 (with `attempts`), else `fresh_draw`; plan_sha256 = sha256 of `genText`; midi_sha256 of `midi::writeSmf(compositionToSmf(score))` |
| Regenerate | new branch before the generate block | `--regenerate` needs `--resume` and reached >= generate; refuses `--attempts`, `--provider`, `--accept-plan-value` (`studio.usage.regenerate`, exit 2) before any save; reads the stored reviewed plan (same source the generate step compiles); `compilePlan` at `--seed` (default newest take's seed); lineage by FR-002; clears `approved`, keeps `approved_take` history; outputs as generate |
| Older flows | regenerate | no `takes`: record take 1 from the stored revision first (Clarifications Q5) |
| Approve | ~830-840 | records `approved_take` = newest n |
| Status | cmdSongStatus (~843) | `takes` (or `takes_note`); `--lineage KIND` filter (fresh_draw, selection, replay, re_render; others `studio.usage.lineage`) |
| Schemas and params | ~913-966 | `regenerate` (boolean) on create; `lineage` (string) on status; `takes` in both outputs |
| Golden | tests/resources/generated/reference/cli/command-catalog.md | regenerated |

Shared file with MG-3352 (stage statuses, same functions): implement the two on one branch in the order MG-3352,
then MG-3361, or rebase the second on the first; the regenerate run sets the MG-3352 render and export stages too.

## Tests

- `cli.studio_song.take_lineage` (tests/cli/studio/song/take_lineage_check.cpp, registered in tests/core/CMakeLists.txt
  beside `studio_song_best_of_n_check`): cases `lineage` (US1: fresh_draw, replay identical, re_render 1 to 2,
  filter), `selection` (`--attempts 3`), `captured` (US2: local-model mock through `Host::localModel`, calls counted),
  `refusals` (regenerate before generate, with attempts or provider), `older` (a flow record without takes).
- Existing: `cli.studio_song.best_of_n_plan`, `backlog.cap_0259.ac03_offline_lane_song`, `core.r6_studio_song_*`,
  `core.studio_song_*`, `cli.r6_studio_song`, `governance.r6_studio_catalog_docs`, `governance.r6_cli_parity`.

CTest regex: `^(cli\.studio_song\..*|core\.r6_studio_song_.*|core\.studio_song_.*|backlog\.cap_0259\.ac03_offline_lane_song|cli\.r6_studio_song|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`

Planted faults: "replay as fresh draw", "seed change as replay", "captured re-render as fresh draw", "a send on
regenerate".

## Complexity Tracking

About 3 h. Splits: AC-3 (trial labels on a flow, so one prompt under two labels gives two fresh draws) as a new id;
the studio window's view of takes to the studio window slot. If the work runs over, the `--lineage` filter moves to
its own small id.
