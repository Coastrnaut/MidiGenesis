# Implementation Plan: Studio AI verbs (Create, Ask, Section edit, Global change)

**Branch**: `feat/mg-3588-3592-proof-d` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free verb layer builds one deterministic user turn per verb from the song (chart text and maps), the selection,
the locks and the critique, and checks the reply: reads it with the MG-3570 chart reader, applies a section fragment to
a copy of the chart with the MG-3573 placement copy, rebuilds the score, and checks scope, locks, fields and no-op with
the existing `makeScopedProposal` and `checkAiChartNotes`. A passing reply becomes a candidate in the MG-3590 store; the
studio shows the preview and applies it through reserve, commit, confirm. Sends go through the MG-3588 route and guard.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (mgl chart reader, chart expansion, generators/edit scoped proposals,
generators/candidate_record), mg_workspace (chart_project, service), mg_qt (MG-3588 route), mg_gui (verb panel, preview)
**Storage**: project workspace (versions, candidates via MG-3590)
**Testing**: Qt-free `core.ai_verbs` (request bytes, reply checks, refusal codes, sibling and boundary invariants, undo
hash) with stored replies; GUI `gui.ai_verbs` (offscreen, fake claude) for preview, Apply, Cancel, ambiguity question
**Target Platform**: Windows x64 of record; Linux and macOS compile
**Project Type**: desktop application + libraries
**Performance Goals**: request build and reply check under 1 s for a 32-lane, 200-bar song
**Constraints**: deterministic request bytes; no truncation; no write without Apply; Qt-free verb layer
**Scale/Scope**: four verbs; one send per action

## Constitution Check

- II Deterministic core: pass (request builder is pure; same inputs give the same bytes).
- III No silent fallback: pass (failures shown; no offline substitute).
- IV MIDI correctness: pass (scope and boundary state checked on rebuilt scores; undo hash exact).
- V Test-first: pass (contract cases precede code).
- Studio 2.0 rules (one workspace, atomic commits, lock checks, stale refusal): pass (commit only through the workspace
  service with base token).
- Qt-free mg_core: pass.

Post-design re-check: pass.

## Project Structure

```text
specs/3589-mg-3589-studio-ai-verbs/  plan.md research.md data-model.md quickstart.md contracts/verbs.md tasks.md
```

```text
include/midigenesis/ai/verbs.h            NEW  Verb, VerbRequest, VerbScope, buildVerbRequest, checkVerbReply, VerbOutcome
src/ai/verbs.cpp                          NEW  request text (fixed section order), context-overflow check, ambiguity finder
src/ai/verb_reply.cpp                     NEW  reply reading, fragment splice into a chart copy, scope/lock/field/no-op checks
include/midigenesis/workspace/chart_project.h EDIT expose the placement splice used by verb_reply (no behaviour change)
src/gui/ai_verb_panel.cpp/.h              NEW  verb choice, sentence, provider/verb/scope line, one question at a time
src/gui/ai_verb_preview.cpp/.h            NEW  before/after bars, changed notes, boundary state, conflicts, unmet clauses, Apply/Cancel
src/gui/simple_compose_page.cpp           EDIT Create routes to the verb panel when Claude Code is the chosen AI; local path unchanged
src/gui/mainwindow.cpp                    EDIT menu/toolbar entries for the verbs; bar-reference links select bars
tests/core/test_ai_verbs.cpp              NEW  core.ai_verbs
tests/gui/test_ai_verbs_gui.cpp           NEW  gui.ai_verbs (offscreen)
tests/fixtures/ai_verbs/                  NEW  small chart songs and stored replies (synthetic; no holdout)
```

**Structure Decision**: verbs are Qt-free so proof D's captured cases (MG-3592) can run in the core suite.

## Complexity Tracking

None.
