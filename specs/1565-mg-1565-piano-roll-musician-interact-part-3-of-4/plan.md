# Implementation Plan: Piano roll findings and note menu from the keyboard

**Branch**: `feat/g-pianoroll-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free resolver (`pianoroll/finding_pair`) maps a located voice-leading finding (MG-742 `theory::Finding`) to its
two notes in the current song: per named track (composition track index) the note starting at the finding's tick,
else the one sounding at it, ties by pitch then note id; it refuses with `pianoroll.finding_not_pair`,
`pianoroll.finding_track_missing` or `pianoroll.finding_note_missing`. It also words a finding for a list row. The
layered roll (`LayeredRollWidget`) gets a voice findings list (a keyboard-focusable list below the roll, hidden while
empty): Enter on a row resolves the finding against the current song and adopts the pair as the selection with the
note cursor on the first voice's note. Shift+F10 and the Menu key open a note context menu at the cursor note's
rectangle (clamped to the roll) with Copy, Duplicate, Delete, Louder and Softer, each running the existing keyboard
path; when the menu hides, focus returns to the roll and the cursor stays on the same note.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the list and menu

**Primary Dependencies**: MG-742 located voice-leading checkers (finding records), MG-419 selection and note cursor,
MG-422 copy/duplicate, layered roll gesture paths

**Storage**: none (view state only)

**Testing**: `core.pianoroll_finding_pair` (Qt-free resolver: start-at-tick, sounding-through, ties, refusals);
`backlog.cap_0198.ac01_enter_selects_finding_note_pair` and `backlog.cap_0198.ac02_shift_f10_note_menu` (offscreen
widget tests through real key events)

**Target Platform**: all; Windows x64 record

**Project Type**: desktop application with Qt-free core

**Performance Goals**: resolving one finding scans two tracks (linear in their notes)

**Constraints**: mg_core Qt-free; selection is never an edit; menu actions use the existing edit path

**Scale/Scope**: one list, one menu

## Constitution Check

- I (Qt-free core): resolver in mg_core, widgets in the GUI. Pass.
- II (offline, deterministic): no I/O; same song and finding give the same pair. Pass.
- IV (MIDI correctness): no song change from selecting; menu actions reuse validated edits. Pass.
- V (verification): planted song with a known parallel-fifth pair, real key events offscreen. Pass.
- Studio 2.0 rules: edits from the menu go through the single edit sink (one undo step). Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/pianoroll/finding_pair.h, src/pianoroll/finding_pair.cpp   # resolver + row wording
src/gui/pianoroll_raster.h/.cpp                                                # findings list, note menu
tests/core_standalone/pianoroll_finding_pair_check.cpp, tests/pianoroll.cmake  # core check
tests/gui/test_layered_roll_interact.cpp, tests/qt/CMakeLists.txt             # AC tests
```

**Structure Decision**: extend the pianoroll module and the layered roll widget; no new window.

## Complexity Tracking

None.
