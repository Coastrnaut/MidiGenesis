# Implementation Plan: Active track kept after an edit (MG-4126)

**Branch**: `fix/mg-4126-active-track` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The shell's layer model (`StudioShell::layers_`) is handed to the roll on every Track manager `layersChanged` (every document change).
Its active track is the first track and never follows the person. Before the hand-over the shell now sets its model's active track to
the roll's (`layers_.setActive(rollEditor_->layers().active())`, src/gui/studio_shell.cpp, the `layersChanged` handler). `setActive`
refuses a deleted or hidden track, and the model's own next visible track stands then. The restored-view path (applyViewSession)
builds its own model from the roll's and is unchanged.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (mg_gui); mg_core untouched
**Testing**: tests/gui/test_active_track_kept_after_edit.cpp (mg_studio_tests, offscreen, real studio window)
**Constraints**: no local build (the processor is full): built and run in batch P's tree; compile checked by reading
**Scope**: one handler, one test

## Constitution Check

- Studio rules: one durable document, one undo step per edit; nothing changes in the song model. Pass.
- Tests: real window, planted fault (today's hand-over). Pass.

## Project Structure

```text
src/gui/studio_shell.cpp                          layersChanged handler: keep the roll's active track
tests/gui/test_active_track_kept_after_edit.cpp   6 cases
```

## Results

(filled after batch P's run)
