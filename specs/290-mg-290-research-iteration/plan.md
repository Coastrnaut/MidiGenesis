# Implementation Plan: MG-290 Research iteration

**Branch**: `worktree-agent-a01a3329e4e92e33b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

One small core fix and one research artifact set.

1. **Fix**: `gen::formTemplate` (src/generators/rhythm_arrangement.cpp) resolves an inline `label:bars,...` string
   through `gen::parseForm` instead of failing with `gen.unknown_form`. Named templates are looked up exactly as
   before. This removes the planner failure (`ai::planFromConstraints` calls `formTemplate(preset.form)`) without
   touching `src/ai`. A Qt-free check executable `planner_forms_check` (CTest `core.planner_inline_forms`) is the
   red/green test.
2. **Re-run**: regenerate `docs/benchmarks/round2-comparative-tuning.json` (`compare_tool run`, full config: 30
   tuning prompts x seeds 2026,7,99, budget 24, 10 000 resamples) and `docs/metrics/validity-study.json`
   (`validity_tool run`). Both existing CTests (`benchmark.comparative_report`, `metrics.validity_report`) then
   pin the new reports.
3. **Backlog + iteration record**: `docs/research/round2-backlog.json` (schema `midigenesis.research_backlog` v1)
   with every MG-286/MG-287 finding as an item, plus iteration 1's before/after record extracted from the pre-fix
   revision `2b960d1` and the regenerated reports by `scripts/research_backlog.py extract`. `check` validates the
   schema, evidence paths, source ids (against `docs/research/sources.json`), statuses, and that the recorded
   "after" values equal the committed reports (and "before" values equal the reports at the recorded revision when
   git can read it). Report: `docs/research/round2-iteration-1.md`. CTests `governance.research_backlog` and
   `governance.research_backlog_negative`.
4. **Reported, not fixed**: chord map on the MGL path (needs `ai::planFromConstraints` to fill
   `PlanSection::harmony`, or the MGL legacy migration / compiler to synthesise a harmony block: `src/ai` or
   `src/mgl`).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX); Python 3 stdlib (`-I`) for the checker

**Primary Dependencies**: mg_core (`gen::formTemplate`, `gen::parseForm`, `gen::genreProfiles`, `ai::planFromConstraints`, `ai::compilePrompt`); existing `compare_tool`, `validity_tool`

**Storage**: `docs/research/round2-backlog.json`, regenerated `docs/benchmarks/round2-comparative-tuning.json`, `docs/metrics/validity-study.json`

**Testing**: CTest `core.planner_inline_forms` (new, Qt-free, every preset incl. core-only), `governance.research_backlog`, `governance.research_backlog_negative`; existing `benchmark.comparative_report`, `metrics.validity_report`, `core.regression_library`, `benchmark.round1_baseline`, `core.metric_baseline`, `perf.ceiling` must stay green

**Target Platform**: Windows x64 native

**Project Type**: core library fix + research documentation tooling

**Performance Goals**: checker < 5 s; benchmark re-run is a one-off (minutes)

**Constraints**: tuning set only; holdout never read; no human data; no Qt/network in core; no edits to src/ai, src/mgl, ledger, owner review

**Scale/Scope**: ~14 backlog items, 1 iteration record

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: deterministic fix; reports regenerated deterministically (timing fields excluded from checks) |
| III Modular engines | Pass: resolver fix stays in generators; planner untouched |
| IV MIDI correctness | Pass: historical named forms byte-identical; regression library unchanged |
| V Test-first | Pass: red log `.autonomy/evidence/MG-290/red-phase-build.log` |
| VI Honest quality | Pass: before/after deltas from stored reports; tuning set only; counterevidence per item; no quality claims |
| VII Provenance | Pass: cites only register sources (checked); original code |

Post-design re-check: pass.

## Project Structure

```text
src/generators/rhythm_arrangement.cpp        # formTemplate: inline spec -> parseForm
include/midigenesis/generators/rhythm_arrangement.h (doc comment only, if declared there)
tests/tools/planner_forms_check.cpp          # new Qt-free check
tests/CMakeLists.txt                         # + MG-290 block
scripts/research_backlog.py                  # new: extract | check
tests/scripts/test_research_backlog.py       # new: negative cases
CMakeLists.txt                               # + governance.research_backlog(_negative)
docs/research/round2-backlog.json            # new
docs/research/round2-iteration-1.md          # new
docs/benchmarks/round2-comparative-tuning.json/.md  # regenerated / updated section
docs/metrics/validity-study.json/.md         # regenerated / updated section
docs/research/round2-musical-intelligence.md # pointer to the iteration
```

## Complexity Tracking

None.
