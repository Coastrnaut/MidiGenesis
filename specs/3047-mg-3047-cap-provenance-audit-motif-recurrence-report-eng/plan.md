# Implementation Plan: MG-3047 Recurrence report: exact recurrence and transformed recall labelled apart

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Compute a recall label for every `HookPlace` where the place finder already sets `semitones` (themes and hook:
`src/analysis/hook_recurrence.cpp` line 223 against `out.reference`; figures: line 398 against `reference`), and emit
it, with per-group counts, only when `hookRecurrenceJson` is asked for it. `studio melody recurrence` gains the
parameter `recall`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `include/midigenesis/analysis/hook_recurrence.h` (`HookPlace` lines 34-42, `hookRecurrenceJson` line 103), `src/analysis/hook_recurrence.cpp` (`Shape` line 72, `rhythmFits` speeds line 117, places lines 216-225 and 394-399, `placesJson` line 415, report JSON line 558), `src/cli/studio/studio_song_measure.cpp` (`cmdMelodyRecurrence` line 121, `recurrenceCatalog` line 127) | **Storage**: none

**Testing**: CTest; `tests/core_standalone/hook_recurrence_check.cpp` gains cases `recall` and `recall_planted` (case loop at `tests/core/CMakeLists.txt` line 286 registers `backlog.r8_316.<case>`; the two new cases get their own `backlog.mg_3047.*` names beside it); `tests/cli/studio_hook_recurrence.cmake` gains one `--params {"recall": true}` call and one byte-identity check

**Target Platform**: Windows x64 of record; Linux, macOS | **Project Type**: Qt-free core analysis plus studio CLI

**Performance Goals**: one pass over places already found | **Constraints**: place finding, counts, metrics `longform.theme_recurrence`, `song.hook_recurrence`, `song.hook_distinctiveness` and default output unchanged; no CHART input; no registry row

**Scale/Scope**: about 2 h; no split needed (GUI marker is a studio-window split)

## Constitution Check

II PASS (deterministic); V PASS (planted faults); offline, read-only PASS; no metric meaning change, so no @2 metric is needed. Post-design PASS.

## Design

- `HookPlace` gains `std::string recall; std::vector<std::string> changes; bool reference = false;` (empty by default, so every other reader is unchanged).
- `recallOf(const Composition& c, const Line& ref, const Line& line, std::size_t at)` (file-local): `speed` = the factor among same, half, double, quarter and four times (changed 2026-12-31) with the smallest sum of the absolute differences from the scaled reference gaps, the first in this order on a tie; changes in fixed order: `transposed` (with `semitones` != 0), `moved_in_scale` (no constant shift), `quarter_speed` (gaps x4), `half_speed` (gaps x2), `double_speed` (gaps /2), `four_times_speed` (gaps /4), `timing_shifted` (any gap that differs from the scaled reference gap: a moved onset or an added rest), `durations_changed` (some duration differs from the scaled reference duration). "Differs" means by a tick or more; place and reference are compared after multiplying out the speed, so nothing is rounded. No change = `exact`.
- Set at lines 223 and 398 right after `semitones`; the reference place gets `reference = true` and `exact`.
- `Json hookRecurrenceJson(const Composition&, const HookRecurrenceReport&, bool recall)`; the two-argument form calls it with false. With true, `placesJson` adds `recall`, `changes`, `reference`, and each theme, `declared_hook` and figure adds `recall_counts` {exact, transformed}.
- `validateRecallLabels(const Composition&, const Json& report)` (declared in the header, used by the planted test): recomputes labels and counts from `note_ids` and refuses any difference with `recurrence.recall_mismatch`.
- CLI: `recall` (boolean) in the `recurrenceCatalog` params schema; `cmdMelodyRecurrence` passes `inv.params["recall"].asBool()`.

## Files

| File | Change |
|------|--------|
| `include/midigenesis/analysis/hook_recurrence.h` | fields, overload, validator |
| `src/analysis/hook_recurrence.cpp` | `recallOf`, label set, JSON, validator |
| `src/cli/studio/studio_song_measure.cpp` | parameter and catalog output description |
| `tests/core_standalone/hook_recurrence_check.cpp`, `tests/core/CMakeLists.txt` | cases `recall`, `recall_planted` |
| `tests/cli/studio_hook_recurrence.cmake` | `recall` call; default output equal to before |
| `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md` | regenerated |

## Tests and planted faults

- `backlog.mg_3047.ac01_exact_and_transformed_apart` (case `recall`): fixture built in the check (theme as written bar 1, unchanged bar 9, +7 bar 17, half speed bar 25, +7 and double speed bar 33, one onset 20 ticks late bar 41).
- `backlog.mg_3047.ac01_planted` (case `recall_planted`, PASS `hook_recurrence_check recall_planted: OK [(]4 rejected[)]`): exact labelled transformed; transposed labelled exact; `half_speed` dropped; a wrong `recall_counts.exact`.
- Regression: `^(backlog\.r8_316\.|cli\.studio_hook_recurrence|core\.theme_recurrence_known_answers|core\.r6_development_detector)`.

## Complexity Tracking

None.

## Change of 2026-12-31

`recallChanges` compares with five speeds instead of the three of `rhythmFits`, because the label compares two places with each other,
not a place with the recorded theme. `rhythmFits` and so the places stay as they are.
