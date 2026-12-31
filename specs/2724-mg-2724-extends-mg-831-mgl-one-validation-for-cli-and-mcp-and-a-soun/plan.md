# Implementation Plan: the adherence report shows whether a PICKUP sounds (MG-2724, extends MG-831)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional top-level `pickup` part to the adherence instrument report (`midigenesis.adherence_instrument/1`), built
from the plan's PICKUP, the compiled plan's time map and the song's notes. Add test assertions for the unknown-engine
hints and the header hints. AC-2 is the existing guide example lint check.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new | **Testing**: CTest (mg_core programs in tests/adherence.cmake)
**Constraints**: mg_core Qt-free; plans without PICKUP give a byte-identical report; failed list, `plan_vs_brief`,
`score_vs_plan` and the MG-2632 baseline keep their meaning; schema name unchanged (optional new part)

## Real code read

- include/midigenesis/analysis/brief_adherence.h:120-126 `InstrumentPlan {targets, realised}`, `instrumentPlanFromMgl`;
  :130 `adherenceInstrumentJson(brief, plan, score)`; :133-142 `adherenceBaselineJson` reads only `plan_vs_brief`
  and `score_vs_plan`.
- src/analysis/adherence/adherence_instrument.cpp:331-366 `instrumentPlanFromMgl` (loadPlanSource, compile seed 1,
  targets from KEY, TEMPO, METER, SECTION); :367-376 the report starts with schema and interpretation and collects
  `failed` from the named parts only.
- include/midigenesis/mgl/ast.h:293 `Document::pickup` (`std::optional<Duration>`).
- include/midigenesis/mgl/timeline.h:38-54 and src/mgl/timeline.cpp:109-115: a pickup is score bar 0 with its own meter;
  the first downbeat is `timeMap.barToTick(1)` (include/midigenesis/core/time.h:83, src/core/time.cpp:113-117).
- include/midigenesis/mgl/pickup.h: the MG-831/MG-1478 warnings, unchanged.
- src/mgl/semantic.cpp:384-385: unknown-engine hint "did you mean X?" or "list registered strategies with
  `midigenesis catalog`". src/mgl/parser.cpp:50-66: header hints `mgl.parse.unsupported_version` "write MGL 1 ..." and
  `mgl.parse.missing_header` "add MGL 1 as the first line".
- tests/r6/mgl_parity/parity_check.cpp: CLI and MCP diagnostics compared field by field, hints included
  (`unit.r6_mcp_validate_matches_cli`, tests/mcp/CMakeLists.txt:164-175).
- tests/mgl/guide_examples_lint_check.cpp:46-57: the frozen findings list; `pickup_melody` has only
  `lint.register.missing`; `core.mgl_guide_examples_lint` (tests/mgl/CMakeLists.txt:268-275).
- tests/adherence.cmake: `core.r6_adherence_planted`, `mcp.r6_evaluate_adherence`, `backlog.r8_359.ac02` (baseline).

## Design

1. brief_adherence.h: `struct PickupTarget {std::string length; Rational quarters;}`; `InstrumentPlan::pickup`
   (`std::optional<PickupTarget>`), set in `instrumentPlanFromMgl` when `doc.pickup` is set (length as written, quarters exact).
2. adherence_instrument.cpp: when `plan.pickup`, add `out["pickup"] = {requested {length, ticks}, realised_ticks, downbeat_tick,
   first_note_tick (earliest note start over all tracks, or null), margin_ticks (downbeat - first note, or null),
   sounds_before_downbeat}`. Every tick is in the song's PPQ: the requested length and the compiled plan's pickup are converted from quarter
   notes, null when that gives no whole tick. The downbeat is the end of the song's first bar when that bar is shorter than the second,
   else 0. Not added to `failed`.
3. Tests: `tests/core_standalone/adherence_pickup_check.cpp` (mg_core) as `backlog.r8_451.ac01` in tests/adherence.cmake;
   `tests/r6/mgl_parity/hint_text_check.cpp` (mg_core; runs the `midigenesis` and `midigenesis_mcp` executables like
   parity_check) as `backlog.r8_451.ac03` (engine hints) and
   `backlog.r8_451.ac04` (header hints); `backlog.r8_451.ac02` = `mgl_guide_examples_lint_check` with the repo root.

## Constitution Check

Qt-free core: yes. Offline, no provider. No grammar, stored-format, prompt, metric row, CHART or GUI change. PASS.

## Project Structure

include/midigenesis/analysis/brief_adherence.h, src/analysis/adherence/adherence_instrument.cpp,
tests/core_standalone/adherence_pickup_check.cpp, tests/r6/mgl_parity/hint_text_check.cpp, tests/adherence.cmake,
tests/mcp/CMakeLists.txt, tests/mgl/CMakeLists.txt.
