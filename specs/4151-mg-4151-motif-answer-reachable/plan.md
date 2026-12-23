# Implementation Plan: Motif answer reachable, relation report readable

**Branch**: `fix/part-edit-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free entry in the motif library builds the answer of chosen bars as a scoped proposal with its report and refuses
empty source bars and locked answer bars with the reason. `studio motif answer` stores it as a waiting candidate (the
`studio part` path: candidate on a draft branch plus a proposal record); the Develop idea panel offers it as a pending
proposal with the same report.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the panel | **Primary Dependencies**: motif library (MG-1070), scoped
proposals (MG-1059), workbench candidates (MG-329) | **Storage**: the song workspace (candidate branch + proposal event) |
**Testing**: Qt-free check through the studio command family; Qt offscreen window test | **Target Platform**: Windows x64
(record) | **Project Type**: CLI + desktop | **Performance Goals**: none | **Constraints**: mg_core Qt-free; no provider;
no change to candidate_record.cpp, candidate_flow.cpp or song_session_workspace.cpp (other agents) | **Scale/Scope**: one
library entry, one command, one panel control group, two tests

## Constitution Check

I Qt-free core (the entry lives in mg_core); II offline; III proposals wait for approval (no commit before Accept); V one
test per AC with the planted fault "no caller"; VI refusals name the reason. PASS before and after design.

## Project Structure

```text
include/midigenesis/generators/motif_develop.h   AnswerRequest, AnswerProposal, answerProposal()
src/generators/motif_develop.cpp                 the entry: checks, figure, answer, placement, report text
src/cli/studio/studio_motif.cpp                  `studio motif answer` (new; collected by studio_sources.cmake)
src/cli/studio/studio_core.h, studio_commands.cpp  addMotifCommands registration
src/gui/develop_idea_panel.{h,cpp}               bar spin boxes, interval, Answer motif button, report label
tests/cli/studio/motif/mg4151_motif_answer_check.cpp   core.mg4151.motif_answer
tests/gui/test_mg4151_motif_answer_window.cpp          test_mg4151_motif_answer_window
```

## Complexity Tracking

None.
