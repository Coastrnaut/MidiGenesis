# Implementation Plan: Plan, render and export statuses of a song are recorded separately (MG-3352)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio song create` gets a `stages` block in its flow record (plan, render, export), saved before each result is
shown, and `studio song status` shows it with a `recover` offer when a valid plan sits behind a failed render. A
committed song without notes becomes render `failed` (`studio.validation.no_notes`, exit 5) instead of exit 0. A failed
export write keeps the draft and records export `failed`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_studio_cli (studio_song.cpp), mg_core; no Qt in the changed code
**Storage**: the flow record in the draft branch's checkpoint drafts (`studio.song`, saveFlow/loadFlow)
**Testing**: CTest; Qt-free test program in tests/cli/studio/song/, in-memory stores (MemoryWorkspaceStore)
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: CLI and MCP tool of the studio
**Performance Goals**: none new (one more flow-record save per run)
**Constraints**: offline; no provider called by the tests or by `recover`; exported MIDI bytes unchanged
**Scale/Scope**: about 2.5 h

## Constitution Check

- I (platforms): no platform code; no `_WIN32`. Pass.
- Qt-free core: the change is in mg_studio_cli and its Qt-free test. Pass.
- Offline default and no resend: `recover` only prints command lines; nothing runs on its own. Pass.
- Durable work first: statuses are saved before they are shown; the draft revision is never removed. Pass.
- Golden hashes: exported MIDI bytes unchanged; the command catalog golden changes because the output schema gains
  `stages` and `recover`, and is regenerated in the same change (named here). Pass.

## Design

| Piece | File | Change |
|------|------|--------|
| Stage record | src/cli/studio/studio_song.cpp | `rec["stages"]` {plan, render, export}; helper `setStage(name, status, code, message)`; reset to `not_reached` at the start of each run (render/export) |
| Plan stage | same, review block | `done` when the reviewed plan is accepted; `failed` with the refusal code on a refused plan (MG-2870) |
| Render stage | same, generate block (~795-807) | after `compilePlan` and the head snapshot: count notes of `head->envelope.score`; zero gives `failed` `studio.validation.no_notes`, else `done` with revision id and content hash; saved with `saveRec` before outputs |
| Export stage | same, outputs (~818-828) | `not_requested` with no `--out`/`--out-dir`/`--plan-out`; writes in the order out, plan-out; with render failed the MIDI is not written (reason "render failed") and plan-out still is; a write error sets `failed` (code, message), the record is saved, then the error returns as today |
| Planted write error | same | writes pass `OutputSave{inv.host.exportFaults.outputSave}` (test switch only; no product host sets it) |
| Exit for no notes | same | the run returns the error `studio.validation.no_notes` after saving; exitCodeFor already maps `studio.validation.*` to 5 |
| Recover | same, `finish` and cmdSongStatus (~843) | `recover` {plan_sha256, commands} when plan `done` and render `failed` |
| Status | cmdSongStatus | shows `stages` (or the note "recorded before stage statuses" when absent) and `recover` |
| Schemas | kCreateOutput (~930) and the status output schema | add `stages` and `recover` |
| Golden | tests/resources/generated/reference/cli/command-catalog.md | regenerated (`mg_core_tests r6_studio_catalog_check docs <path> --write`) |

## Tests

- `cli.studio_song.stage_status` (new program tests/cli/studio/song/stage_status_check.cpp, registered in
  tests/core/CMakeLists.txt beside `studio_song_offline_lane_check`): cases `no_notes`, `recover`, `export_fail`,
  `unchanged`; in-memory stores; offline lane or a local-model mock through `Host::localModel`.
- Existing: `cli.studio_song.best_of_n_plan`, `backlog.cap_0259.ac03_offline_lane_song`, `core.r6_studio_song_flow`,
  `core.r6_studio_song_fallback_announced`, `core.studio_song_accept_plan_value`, `core.studio_song_plan_prompt`,
  `cli.r6_studio_song`, `governance.r6_studio_catalog_docs`, `governance.r6_cli_parity`.

CTest regex: `^(cli\.studio_song\..*|core\.r6_studio_song_.*|core\.studio_song_.*|backlog\.cap_0259\.ac03_offline_lane_song|cli\.r6_studio_song|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`

Planted faults: "status success" (render `done` for a song without notes), "plan not offered" (no `recover` with plan
done and render failed), "song marked failed with the draft hidden" (render not `done` or hash missing after an export
failure), "export marked done" (export `done` after the planted write error).

## Complexity Tracking

About 2.5 h. Split already made: the studio window's view of the statuses goes to the studio window slot.
