# Implementation Plan: MG-2430 AI changes announced on the accessibility tree

**Branch**: `2430-mg-2430-extends-mg-308-accessibility-research` (work on group branch feat/r7-g110-studio-window) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2430-mg-2430-extends-mg-308-accessibility-research/spec.md`

## Summary

When the person approves an AI-authored composer proposal and it is stored as a new version, the studio raises one
polite announcement through the MG-537 alert centre ("AI change applied: ..."); a refused approval of an AI change is
announced as not applied. The wording comes from a Qt-free rule in mg_core (role, changed tracks and bars from a diff
of the song before and after, author label, version, "Undo reverts it"), checked by a core program; a Studio 2.0
offscreen test records announcement events with an accessibility update handler and has a planted variant that
restores the MG-308 passed behaviour (count-only announcement).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6.11 Widgets for the GUI layer only
**Primary Dependencies**: mg_core (score, time map, orchestration ProposalAuthor), Qt Widgets and QAccessible (GUI)
**Storage**: none (announcement text is not persisted; the alert centre keeps its in-memory history of 20)
**Testing**: mg_core_tests core program (`backlog.r8_157.wording`), mg_studio_tests Qt test on the offscreen platform
(`backlog.r8_157.ac01`, `backlog.r8_157.ac01_planted`)
**Target Platform**: Windows x64 of record; Linux and macOS development builds compile the same code
**Project Type**: desktop application (Qt-free core plus Qt GUI)
**Performance Goals**: one diff of two songs per approval (linear in notes); no measurable cost
**Constraints**: mg_core never links Qt; no provider call (offline engines only); no focus move, no window; no prompt or
response text, keys, tokens or paths in the text
**Scale/Scope**: 2 new core files, 1 core check, 1 Qt test, small edits to accessible_alerts, composer_session and
mainwindow

## Constitution Check

- I Native toolchains: MSVC/CMake only; no new tool. PASS.
- II Local-first, offline, deterministic core: text rule is pure and Qt-free; tests use the offline engines. PASS.
- III Modular engines and safe optional integrations: the alert is a new source of the existing alert centre. PASS.
- IV Verified MIDI correctness: read-only diff of two songs; no MIDI written. PASS.
- V Proportionate, honest verification: one core check, one Qt test with a planted variant; offscreen evidence only,
  Narrator/NVDA walkthroughs stay with the owner (MG-540). PASS.
- VI Honest, measurable quality: success criteria are counts of events. PASS.
- VII Provenance, privacy and licence: the author label is the recorded provider and model or "offline engines";
  no credentials or content in the text. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2430-mg-2430-extends-mg-308-accessibility-research/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/ai-change-announcement.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/ai_change_announcement.h   # new, Qt-free
src/shell/ai_change_announcement.cpp                 # new, Qt-free
src/gui/accessible_alerts.h/.cpp                     # AlertKind::AiChange
src/gui/composer_session.h/.cpp                      # aiChangeDecided signal after approveRow
src/gui/mainwindow.cpp                               # posts it through the alert centre
tests/core_standalone/ai_change_announcement_check.cpp
tests/gui/test_ai_change_announcement.cpp
tests/accessibility_gate_ext.cmake                   # registers backlog.r8_157.wording
tests/qt/CMakeLists.txt                              # registers backlog.r8_157.ac01 and _planted
```

**Structure Decision**: the wording rule sits next to the other Qt-free shell accessibility rules (a11y_rules,
MG-2787); the GUI keeps only the wiring.

## Complexity Tracking

No constitution violations.
