# Implementation Plan: song flow dry-run prerequisites and a refused plan re-opened at its error (MG-2870)

**Branch**: `feat/g-album-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Three small records built in a new file `src/cli/studio/studio_song_launch.cpp` (declared in `studio_song_launch.h`): the launch
prerequisite list, the refused-plan record and the retained-work record. `src/cli/studio/studio_song.cpp` gets four hook lines: the
would_send result, the consent/budget error result, the refused-plan error result (also stored in the flow record) and the status result.
The create and status output schemas name the new fields. A new Qt-free-host test program drives `midigenesis_ws` in process with mock
scripts.

## Technical Context

**Language/Version**: C++20, mg_studio_cli (Qt-free)

**Primary Dependencies**: `orch::LlmPlanOutcome`, `orch::PlanAsk::repairTurns`, `orch::kMaxLlmPlanRepairTurns`, `sha256Hex`

**Testing**: `cli.studio_song_launch` (new `tests/cli/studio/song/song_launch_check.cpp`, registered next to cli.r6_studio_song): dry runs
(all ok, no consent, no budget) with 0 calls and no branch; a mock answering an invalid plan twice: create error result and status show
`refused_plan` and `retained`; planted copies without `located` or `repair_limit` rejected by the same check; `cli.r6_studio_song`
unchanged.

**Constraints**: mock and replay only; no resend; exit codes unchanged; earlier fields unchanged

## Constitution Check

| Rule | Result |
|---|---|
| Offline default, consent, no silent fallback | Pass: same dispatch path; refusal still stops without `--fallback offline` |
| II Qt-free core | Pass: studio command library only |
| V Honest verification | Pass: planted results rejected |

Re-checked after design: no change.

## Design

- `launchPrerequisites(providerName, refusedAt)`: `[brief ok, provider ok (name), consent ok|refused|not_checked, budget ...]`.
- `refusedPlanJson(outcome, repairTurnsUsed)`: `attempt`, `text_sha256` and `lines` of `outcome.refusedMgl`, `located` = first reason with a
  non-empty `where`, else the first reason; `reasons` count; `repair_turns_used`; `repair_limit` = `kMaxLlmPlanRepairTurns`.
- `retainedJson(draft, reached, headRevision)`: `{draft, steps: [brief .. reached], revision}`.
