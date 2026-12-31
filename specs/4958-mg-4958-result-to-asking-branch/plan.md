# Implementation Plan: Results go to the branch the person asked on (paid path)

**Branch**: `feat/mg-4958-paid-path` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4958-mg-4958-result-to-asking-branch/spec.md`

## Summary

The studio builds the AI verbs tab, the candidate list and the plan editor with the fixed branch "main". The shell now gives each
of them the branch in front when it is built and after each switch. The AI verbs tab also remembers the branch at Prepare. It uses
that branch until the result has ended, and offers Apply only while that branch is in front.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (src/gui only)

**Storage**: the song workspace and the stored answers of MG-5231; no new record, field or file format

**Testing**: Qt Test under `tests/gui`, offscreen, with stand-ins for the AI

**Target Platform**: Windows x64 of record; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop app

**Performance Goals**: a change without a switch adds one comparison of two short strings per tab, and a change in the AI verbs tab one
read of the list of branches

**Constraints**: one new line and one new sentence of shown words (W6, W7); no request more than today; a request on the main line is byte for byte as before

**Scale/Scope**: three panels and the shell wiring

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I, II, III | Pass. Widgets code only; the core and the provider routes are untouched. |
| IV | Pass. No import, export or score code changes. |
| V, VI | Pass. Every requirement has a test that is written first; plants are kept as patches and are not run (decision 484). |
| VII | Pass. The branch id is already on the opening line of a call; nothing is added to a request or a log. |
| Studio 2.0: one revision path, no silent retry | Pass. Writes go through the workspace service with its version check; nothing is sent again. |

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4958-mg-4958-result-to-asking-branch/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/window.md
└── checklists/
```

### Source Code (repository root)

```text
src/gui/
├── ai_verb_panel.{h,cpp}        # setBranch, the branch of the request, Apply only on its own branch, answers laid aside
├── ai_answer_box.{h,cpp}        # two boxes change places in what they hold
├── candidate_flow_panel.{h,cpp} # setBranch; the open edit window keeps the list of its own branch alive
├── plan_editor_panel.{h,cpp}    # setBranch for a field the person did not touch
└── studio_shell.cpp             # gives the three tabs the branch in front
tests/gui/
├── mg4958_song.h                          # the song with two branches and the AI stand-in (from d2fb3973af)
├── test_mg4958_results_follow_branch.cpp  # through the window; builds on the code before
└── test_mg4958_answer_waits.cpp           # the panels alone: two answers, a branch that is gone, the edit window
docs/guides/professional.md      # one paragraph
```

**Structure Decision**: the panels keep their constructors, so the new-song window and the existing tests build unchanged.

## Complexity Tracking

No violations.
