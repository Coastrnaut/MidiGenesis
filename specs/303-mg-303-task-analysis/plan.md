# Implementation Plan: MG-303 Task analysis

**Branch**: `worktree-agent-a412c00394fbe84b7` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/303-mg-303-task-analysis/spec.md`

## Summary

A hand-written analysis document, `docs/round3/ux/task-analysis.md`, maps six journeys (J1..J6). Each journey
has a Mermaid flowchart, novice and experienced step tables, a failure-point table, a summary table and a
Round 3 targets table. Every step references MG-302 inventory ids. A standard-library Python checker,
`scripts/task_analysis_check.py`, parses the document and validates it against the committed
`docs/round3/ux/inventory.json`: references, step ids, diagram nodes, counts, who-values and target verdicts.
A negative test, `tests/scripts/test_task_analysis_check.py`, mutates a copy of the document and expects each
defect class to fail. Both are registered in CTest as `ux.task_analysis` and `ux.task_analysis_negative`,
outside the Qt block, so they also run in the Qt-free core build. Research source: S303 (NN/g task analysis).

## Technical Context

**Language/Version**: Python 3.10+ (standard library only), Markdown with Mermaid.

**Primary Dependencies**: The MG-302 committed inventory (no Qt at check time).

**Storage**: Docs files only.

**Testing**: CTest `ux.task_analysis` (positive) and `ux.task_analysis_negative` (unittest).

**Target Platform**: Windows dev host; the checker itself is platform-neutral.

**Project Type**: Design documentation with an executable checker.

**Performance Goals**: Check under 2 s.

**Constraints**: No network access. No user-profile paths. No claims of participant evidence.

**Scale/Scope**: 6 journeys, roughly 80 steps, roughly 25 failure points.

## Constitution Check

| Principle | Status |
|---|---|
| I Native | Pass. Documentation plus a Python dev checker, as with the existing governance checkers. |
| II Core Qt-free | Pass. No code change in core; the check runs in the core preset too. |
| V Test-first | Pass. The negative test and a red log are recorded before the document and checker exist. |
| VI Honest claims | Pass. Labelled as an analyst walkthrough with no participants and no timings. |
| VII Privacy | Pass. No personal data. |

The post-design re-check is unchanged: pass.

## Project Structure

### Documentation (this feature)

```text
specs/303-mg-303-task-analysis/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/document-format.md
├── checklists/requirements.md, checklists/task-analysis.md
└── tasks.md
```

### Source Code (repository root)

```text
docs/round3/ux/task-analysis.md            # the analysis
docs/round3/research/mg-303-task-analysis.md
scripts/task_analysis_check.py             # checker (check [--doc] [--inventory])
tests/scripts/test_task_analysis_check.py  # negative tests
tests/CMakeLists.txt                       # ux.task_analysis, ux.task_analysis_negative (governance block)
docs/research/sources.json, source-register.md  # S303
```

**Structure Decision**: The checker sits next to the other governance checkers, and the tests are registered in
the Python governance block so they run in both presets.

## Complexity Tracking

None.
