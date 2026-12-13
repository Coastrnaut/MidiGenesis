# Implementation Plan: Valid but empty plans

**Branch**: `feat/b1000-plan-honesty` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One small function looks at a finished song and returns its flags. Every place that shows or counts a plan asks that
function and adds the flags to what it already says. Four more small functions answer the author's other questions.

## Technical Context

**Language/Version**: C++20, Qt-free core | **Primary Dependencies**: `core`, `mgl`, `analysis`, `orchestration`
**Testing**: one new test program with eight CTest cases | **Target Platform**: Windows, Linux, macOS
**Constraints**: no additional provider request; no change to a record without flags; no regular expressions

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Local-first, offline, deterministic | Pass: no connection, same input gives same output |
| III, IV | Pass: locks and approvals are not touched |
| V Test-first, evidence-backed | Pass: planted cases; written, run deferred to the final test run |
| VI Honest quality claims | Pass: the texts say what the flags do not prove |
| VII Provenance, privacy, licence | Pass: made-up plans only; no recorded file is changed |

Post-design re-check: unchanged (pass).

## Design

1. `analysis::songFlags(song)` in `song_flags.h` returns the flags; `countsApart` marks the three that leave the success count.
   `songFlagsJson` and `songFlagsText` are the only two ways they are written.
2. `mgl::checkPlan` already compiles the plan once to find engine errors. It keeps that song for the flags, so checking costs
   no second compile. `PlanCheck::flags` feeds `mgl validate`, `mgl.validate`, `mgl.lint` and the song planner.
3. The planner stores `flags`, `translation` and `repair` in the result event (only when not empty) and reads them back into the
   attempt view. `flowSnapshot` adds the flags and dropped material to its note; `studio song create` and `status` print them.
4. `role_context.cpp` adds `song_flags` to the context of every AI role when the song has any.
5. The benchmark cell gets `flags`; the arm summary gets `flagged` when it is not 0. Comparisons stay as they are, because their
   rules were registered; the limitation text names the cells.
6. `orchestration/plan_report.h`: `planTranslation(brief, plan)` and `planRepairReport(before, after, reasons)`. The repair report
   works on the text, statement by statement, so it also works when the first answer is not valid MGL.
7. `CompileResult::motifOccurrences`, filled where the compiler lays each statement of a theme.
8. `mgl/value_ranges.h`: for each number, up to 11 values over its allowed range are compiled and the notes compared.

## Project Structure

```text
include/midigenesis/analysis/song_flags.h, src/analysis/song_flags.cpp                  # new
include/midigenesis/orchestration/plan_report.h, src/orchestration/plan_report.cpp      # new
include/midigenesis/mgl/value_ranges.h, src/mgl/value_ranges.cpp                        # new
src/mgl/editor.cpp, src/mgl/compiler.cpp                                                # flags of the check; occurrences
src/orchestration/llm_song_plan.cpp, src/orchestration/roles/role_context.cpp           # stored with the plan; AI context
src/composer/ai_song_flow.cpp, src/cli/mgl_cli.cpp, src/cli/studio/studio_song.cpp      # shown to the user
src/mcp/tools/{mgl,authoring,inspection}_tools.cpp                                      # shown to the AI
src/evolution/comparative_benchmark.cpp                                                 # counted apart
tests/mgl/plan_honesty_check.cpp, tests/mgl/CMakeLists.txt, tests/test-audit.tsv        # tests
```

**Structure Decision**: no data-model.md; the fields are in [contracts/flags.md](contracts/flags.md).

## Complexity Tracking

None.
