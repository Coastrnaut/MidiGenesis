# Implementation Plan: Timeline and inspector follow the active track after Alt+Up/Down

**Branch**: `feat/mg-4479-4635-lock-ref-write-order` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4519-mg-4519-timeline-follows-active-track/spec.md`

## Summary

Nothing writes a roll's move to another track into the shell's shared selection, which the timeline and the inspector read.
One shell function, "follow the roll's track", applies the spec's rule (no track: nothing; a selected track: make it the
active one; another track: select only it). It is called for the person's own moves only: Alt+Up/Down in the layered roll
(the view's `activeTrackChanged`, emitted by the keyboard move), Alt+Up/Down in the single-track roll
(`PianoRollWidget::activeTrackChanged`), Alt+Left/Right (studio_shell.cpp:2508) and opening a finding (:2542). The song-open
default (:592) and the timeline's and Tracks panel's own activations (:597, :631, :634) are not routed through it, so a
selection of several tracks is kept and opening a song selects nothing new.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (src/gui); the shared selection (src/timeline/selection.cpp) is unchanged

**Primary Dependencies**: SharedSelection (selectTrack, setActiveTrack, isSelected), LayeredRollWidget, PianoRollWidget, ContextInspector, TrackPanel

**Storage**: none (selection is not stored; no version, no undo step)

**Testing**: QtTest in mg_studio_tests (tests/gui glob), offscreen, through MainWindow and its studio shell

**Target Platform**: Windows x64 of record; Linux and macOS build the same

**Project Type**: desktop app

**Performance Goals**: none new

**Constraints**: no change to SharedSelection's rules (it is in the Qt-free timeline library used by other callers); no new text

**Scale/Scope**: studio_shell.cpp/.h (one function and four connections or calls), one new test file

## Constitution Check

I-VII pass: GUI only, Qt-free core untouched, no new text, no sends; human control kept (the person's selection is not cut).
Studio 2.0: no version or undo step (FR-008). Re-check after design: pass.

## Project Structure

```text
specs/4519-mg-4519-timeline-follows-active-track/  plan.md research.md data-model.md quickstart.md contracts/follow-roll-track.md checklists/ tasks.md
src/gui/studio_shell.h/.cpp   followRollTrack(StableId); connections to the layered view's and the single-track roll's activeTrackChanged; calls after :2508 and :2542
tests/gui/test_mg4519_follow_active_track.cpp   new (glob: test_mg4519_follow_active_track); row in tests/test-audit.tsv
```

**Structure Decision**: the shell owns the shared selection, so the rule lives there.

## Design

1. `void StudioShell::followRollTrack(StableId id)`: `if (id == 0) return; if (selection_.isSelected(id)) selection_.setActiveTrack(id); else selection_.selectTrack(id);`
   Both calls do nothing and notify nobody when the state already matches (selection.cpp:26-41), so an echo changes nothing.
2. Layered roll: connect `rollEditor_->view()`'s `LayeredRollWidget::activeTrackChanged` (keyboard moves, pianoroll_raster.cpp:1075-1098) to `followRollTrack`. The editor's `activeTrackShown` is not used: it also fires for programmatic changes (song open, timeline activation), which is the naive build's fault.
3. Single-track roll: connect `w_->pianoRoll()`'s `PianoRollWidget::activeTrackChanged` (Alt+Up/Down in the classic roll) to `followRollTrack`. The existing Tracks-panel row update (mainwindow.cpp:688-692) stays; with the selection now following, the inspector and timeline agree.
4. Alt+Left/Right and finding: after a successful `setActiveTrack` at studio_shell.cpp:2508 and :2542, call `followRollTrack` with the roll's active track.
5. Tracks panel's current row: the shell's selection listener already moves the timeline; the row follows through point 3 for the single-track roll; for the layered roll, the selection listener sets the Tracks panel row without emitting `trackActivated` (TrackPanel::setCurrentCell, as mainwindow.cpp:691).
6. Second editor window: its own roll is not connected (aux_window.cpp:50-54), so FR-007 holds.

## Testing

`test_mg4519_follow_active_track`, offscreen, `MainWindow` with tracks Lead (program 79), Bass (37), Drums (counted from 0, as in the spec):
- US1: Lead activated in the Tracks panel; Alt+Down in the layered roll → selection active = Bass, timeline marks Bass,
  Tracks panel row = Bass, inspector Set instrument 33 (the stored number, from 0) → Bass program 33, Lead 79; Rename and Lock act on Bass.
  The same through the single-track roll.
- US2: Ctrl+click Bass in the timeline with Lead selected → {Lead, Bass}, active Bass; Alt+Up to Lead → both kept;
  Alt+Down from Bass to Drums → {Drums}.
- US3: back/forward (Alt+Left/Right) and opening a finding follow the rule; a fresh song open selects nothing; the aux
  window's Alt+Down leaves the shared selection; undo count and revision unchanged by every move.
Plants (`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4519-plant-NN-*.patch`, logs `spec-handover/mg-4519/`):
- 01-no-layered-connection (point 2 removed) → US1 layered case red;
- 02-no-single-connection (point 3 removed) → US1 single-track case red;
- 03-always-one-track (followRollTrack always `selectTrack(id)`, and connected to `activeTrackShown`) → US2 red and the song-open case red.

## Complexity Tracking

None.
