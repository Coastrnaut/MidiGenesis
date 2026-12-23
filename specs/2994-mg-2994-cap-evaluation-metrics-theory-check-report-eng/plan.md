# Implementation Plan: MG-2994 Theory check report

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2994-mg-2994-cap-evaluation-metrics-theory-check-report-eng/spec.md`

## Summary

A pure function in mg_core turns the theory check's own result (the three family reports and rule outcomes that
`cmdTheoryCheck` already builds) into `mg.theory.check_report/1`: one entry per finding with convention, scope, version,
hash and located notes, and one line per selected rule. `studio theory check --report` adds it as `result.report`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `theory` (checkers.h, checkers_harmony.h), mg_studio_cli (`src/cli/studio/studio_theory.cpp`) | **Storage**: none

**Testing**: CTest; a cmake -P driver `tests/r6/theory/cli/theory_report_cli.cmake` (modes `report` and `planted`, using `theory_cli_common.cmake` like MG-2700's `theory_details_cli.cmake`) and a planted-report validator in the same driver

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library + studio CLI

**Performance Goals**: report under 50 ms per fixture song (it walks findings already computed)

**Constraints**: output without `--report` byte-identical (MG-757 goldens, MG-2700 details test); checker reports untouched; no provider; Qt-free core

**Scale/Scope**: about 2.5 h; studio theory view display is a studio window split

## Constitution Check

II PASS (deterministic, fixed table); V PASS (planted cases); VI PASS (observations stay observations: scope carried from the checker); offline PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/theory/check_report.h` (new), `src/theory/check_report.cpp` (new; picked up by the module glob in `src/CMakeLists.txt:19-22`) | `Json checkReport(const Json& checkResult, const Composition* song)`; fixed table rule id -> (document, version, section, title) for the eight vl.* rules (theory-definitions.md sections 3-10, v2 rule `vl.dim_to_perfect_fifth` from theory-definitions-v2.md V11), `cad.type` (section 11) and the six `metric.voice.*` ids (formula version 1); located notes from `voices`, `tracks`, `evidence.from/to.pitches/tick` or `evidence.pitch/tick`; local sharp spelling (C4 = 60) |
| `src/cli/studio/studio_theory.cpp` | `check.flags = {"details", "report"}` (line 844); in `cmdTheoryCheck` after line 339: `if (inv.params["report"].asBool()) j["report"] = theory::checkReport(j, songOrNull);`; catalog params and output schema gain `report` (lines 722-743) |
| `tests/resources/generated/reference/cli/command-catalog.md` and `tests/resources/generated/reference/interfaces/interface-index.json` | regenerated (`cmake -DCLASS=catalogs ... -P cmake/goldens_update.cmake`; interface index `MODE=write`) |
| `tests/r6/theory/cli/theory_report_cli.cmake` (new) | `report`: main-01 song and the dev fixture with a planted parallel fifth; every entry has the FR-002 fields, every selected rule one line; the result without `--report` equals the result with it minus `report`; `planted`: three mutated copies of a good report (version removed, located notes emptied, one rule line dropped) each fail the same validator |
| `tests/cli/CMakeLists.txt` | after line 1213: `backlog.mg_2994.ac01_report_named_located`, `backlog.mg_2994.ac01_planted` (PASS "theory_report: OK report", "theory_report: OK planted \\(3 rejected\\)") |

## Planted faults

Report without `definitions_version` on one entry; an entry with `located_notes: []`; the rule list missing `vl.unresolved_seventh` while the check marked it not applicable.

## Complexity Tracking

None.
