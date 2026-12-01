# Implementation Plan: MG-520 Piano key audition

**Branch**: worktree branch (spec dir `520-mg-520-piano-key-audition`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

- **GUI**: `src/gui/key_audition.{h,cpp}`
  - `KeyAuditioner`:
    - `press(pitch)` builds a one-note composition with `exporter::makePitchPreview`. It uses the active track's program and channel and a length of 3840 ticks, which is 4 s at 120 BPM. The audition is claimed on the shared transport as the instrument-preview owner with the label "key audition", using the selected instrument backend, and then played. Repeated presses reuse the MG-518 cache.
    - `release()` and `cancel(reason)` stop the transport and release it when the audition owns it.
    - It listens to `TransportService::preempted`, so another owner ends the audition. An application-wide event filter stops it on `ApplicationStateChange` to inactive, and the destructor stops it.
    - State: `active`, `pitch`, `lastStopReason`, `statusText`. Signals: `started`, `stopped`.
  - `PianoKeyboardWidget` (`pianoKeyboard`): a vertical strip.
    - Mappings: `setRowMapping(topPitch, rowHeight)` for the legacy roll, or `followViewport(roll::Viewport)` for the layered roll.
    - Mouse: press, glide to another key and release.
    - Keyboard: Up/Down move the focused key. Space or Enter plays while held, with auto-repeat ignored, and Escape cancels. While focused, the strip accepts ShortcutOverride for these keys so the global Space=Play shortcut does not fire (analysis I1).
    - Focus-out and hide cancel the audition.
    - Accessibility: the accessible name is "Piano keyboard (audition)", and the accessible description names the focused key, e.g. "C4 (60)". C keys carry text labels, and the focused key has a dashed outline as well as its colour.
- **MainWindow**: the central splitter holds a container with the keyboard strip next to the existing `PianoRollWidget`. The strip uses the roll's `topPitch()` and `noteHeight()`. The active track comes from `roll_->track()`, the backend from `instrumentPreview_->backend()`. Accessors: `keyAuditioner()` and `pianoKeyboard()`.
- **Lock fix** (MG-515 follow-up):
  - Core: `edit::setTrackProgram` refuses a locked track with `edit.locked`, which covers every caller.
  - The track panel's program spin box is disabled on locked tracks. When a change is refused, the panel shows the reason as the spin box tooltip/status and refreshes back to the document value.
- `PianoRollWidget::topPitch()` accessor.

## Technical Context

**Language/Version**: C++20 /W4 /WX, Qt 6 Widgets
**Testing**:
- `tests/gui/test_key_audition.cpp` (RUN_SERIAL; it starts the studio):
  - Press plays the right pitch and program through the transport. Release stops and releases it.
  - Every stop path (release, focus lost, hide, Escape, application deactivation, preemption, destruction) leaves the transport idle and the next read silent.
  - Gliding between keys retriggers.
  - The keyboard path ignores auto-repeat.
  - Mappings: the legacy rows and an MG-407 viewport.
  - Repeated presses cause one render (MG-518).
  - The song and the undo stack are unchanged.
  - The accessible name and description are set.
- Lock fix:
  - `tests/unit/test_edit.cpp` checks that a locked program change is refused with `edit.locked`.
  - The same studio test checks that the track panel program box is disabled and that a refused edit leaves the document and undo stack unchanged.

## Constitution Check

The core stays Qt-free; the lock check lives in the core edit operation. Locks are enforced for every caller. Auditioning never edits the song. No device claim is made. Pass.

## Project Structure

```text
src/gui/key_audition.{h,cpp} (new); src/gui/mainwindow.{h,cpp}; src/gui/editors.{h,cpp}
src/generators/edit.cpp (setTrackProgram lock check)
tests/gui/test_key_audition.cpp; tests/unit/test_edit.cpp; tests/CMakeLists.txt (RUN_SERIAL)
docs/round3/ux/capability-map.md (pianoKeyboard), inventory regenerated
docs/round3/research/mg-520-piano-key-audition.md (S300, S151 reused)
```
