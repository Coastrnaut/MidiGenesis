# Implementation Plan: MG-3111 A notes-per-bar range for a contextual regeneration, with the realised density and "met"

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`edit::Steering` (MG-2582) gains an optional range `perBarLow..perBarHigh` (0..0 = none). `applySteering` reshapes the
fresh notes toward the range with the existing `makeSparser` / `makeDenser`; `measureSteering` reports the realised
note starts per bar and met / not met. `validateContextRequest` refuses mixes and bad bounds. The JSON field
`notes_per_bar` is written only when set, so every existing record, digest and payload keeps its bytes.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free) | **Primary Dependencies**:
- `include/midigenesis/generators/steering.h` (struct `Steering` with `any()` and defaulted `==`; `SteeringResult` with `densityReached`);
- `src/generators/steering.cpp` (`makeSparser` line 72, `makeDenser` line 81, `Steering::text` line 213, `steeringToJson` line 221, `steeringFromJson` line 229, `applySteering` line 243, `measureSteering` line 259 with the early return for no replaced notes);
- `src/generators/edit.cpp` line 701 (the engine calls `applySteering` after `resolveFreshNotes`, then the protection step may remove notes, which the report measures afterwards);
- `src/orchestration/contextual_actions.cpp` (`validateContextRequest` line 333, `contextRequestToJson` line 378, `ContextActionPreview::text` line 448, offline preview loop lines 548-575, provider payload steering block lines 588-591);
- `src/orchestration/variants/variant_jobs.cpp` lines 64 and 87-90 (variant records write and read steering through the same JSON pair).
**Storage**: the steering object inside context action requests, variant job records and the provider payload | **Testing**: CTest, core standalone check `tests/core_standalone/steering_range_check.cpp` registered in `tests/ai_actions.cmake`

**Target Platform**: all | **Project Type**: library (mg_core) | **Constraints**: requests without a range are byte-identical; no provider call in tests; no registry row; no CHART input

**Scale/Scope**: about 2.5 h core; GUI split 3111-gui (about 1 h)

## Constitution Check

I Qt-free core PASS. II replay PASS (field absent = no range; old bytes unchanged). V planted PASS. Offline / consent PASS (the provider payload carries the range only when set, through the existing preview and create path). Post-design PASS.

## Design

- **Steering** (header): `int perBarLow = 0, perBarHigh = 0;` with `bool hasRange() const { return perBarHigh > 0; }`; `any()` stays `*this != Steering{}` (now true with a range). `text()` adds "2-4 notes per bar".
- **JSON**: `steeringToJson` adds `"notes_per_bar": {"low": L, "high": H}` only when `hasRange()`. `steeringFromJson`: absent → 0..0; present must hold whole numbers 1 ≤ low ≤ high ≤ 32, else `steer.bad` ("the notes-per-bar range needs whole numbers 1 to 32, low not above high").
- **Bars of a region**: `regionBars(tm, begin, end) = tm.tickToBar(end - 1).bar - tm.tickToBar(begin).bar + 1` (at least 1), meter-aware through the time map.
- **applySteering**: when `hasRange()` and `relative density == Free`: `keptStarts` = distinct start ticks of `place.kept` in [begin, end); `hi = max(0, H·bars − keptStarts)`, `lo = max(0, L·bars − keptStarts)`; if `e.size() > hi` `makeSparser(e, hi, tm)`; if `e.size() < lo` `makeDenser(e, lo, tm, place.end, place.kept)`. Applies to drums and percussion too (before the `place.pitched` block).
- **measureSteering**: when `hasRange()`: `starts` = distinct start ticks of the track's notes in [begin, end) in `after` (kept included); `perBar = starts / bars`; `r.perBar = perBar`, `r.rangeAsked = true`, `r.densityReached = L ≤ perBar ≤ H`; text appends "; X.XX notes per bar (asked L-H): met" or "...: not met". This runs before the existing early return, so a region that had no notes still gets its line.
- **validateContextRequest**: `ctx.steering` when the range is set with a relative density choice ("a notes-per-bar range replaces the density choice"), and for out-of-range bounds (same rule as the JSON). Revise with steering is already refused.
- **Preview**: the existing "Asked for:" line now names the range through `text()`; the per-track lines come from `measureSteering` unchanged in place.

## Files

| File | Change |
|------|--------|
| `include/midigenesis/generators/steering.h` | range fields, `hasRange`, result fields `perBar`, `rangeAsked` |
| `src/generators/steering.cpp` | text, JSON, bars helper, apply, measure |
| `src/orchestration/contextual_actions.cpp` | two refusals in `validateContextRequest` |
| `tests/core_standalone/steering_range_check.cpp` (new) | cases below |
| `tests/ai_actions.cmake` | registration |

## Tests and planted faults

`steering_range_check CASE` (links mg_core only), registered as `backlog.mg_3111.<case>`:
- `ac01`: a 4-bar 4/4 song with a lead track; through `ContextActionService::preview` (offline route, regenerate section, seed 1) on two fixtures: busy (8 starts per bar) and sparse (1 per bar); range 2-4; each line contains "notes per bar (asked 2-4): met" and the parsed value lies in [2, 4].
- `ac01_unchanged`: the same requests without a range give the same `contextRequestToJson` bytes, digest and preview text as a stored copy computed before applying the range code path (Steering default), and `steeringToJson` of a default-plus-density steering has no `notes_per_bar` key; a stored steering JSON without the key reads as no range.
- `ac01_refusals`: range with density "denser" → `ctx.steering`; low 0, high 33, low 5 high 4 → `ctx.steering`; JSON with `notes_per_bar` {low: 3, high: 2} → `steer.bad`.
- `ac01_planted` (planted faults, each must be rejected by the same assertion as ac01): (1) the range step skipped in `applySteering` (simulated by measuring the engine's notes against the range without reshaping: the busy fixture reports "not met"); (2) a report that says "met" for 8.00 per bar against 2-4 (a hand-made `SteeringResult` fed to the line check); (3) the realised value counted over the fresh notes only, ignoring kept notes (a fixture with a locked note per bar where only the full count lies in range). Prints `steering_range_check planted: OK (3 rejected)`.

Feature regex: `^backlog\.mg_3111\.ac01(_unchanged|_refusals|_planted)?$`.
Regression regex: `^(core\.contextual_actions|core\.r6_variant_jobs.*|backlog\.r8_309\.ac0[12])$` (the studio window steering tests need the Qt preset).

## Proposed splits

3111-gui: two spin boxes "Notes per bar from / to" in `src/gui/context_action_dialog.cpp` beside the density choice (density set to Free and disabled while a range is set), studio window slot, about 1 h.

## Complexity Tracking

None.
