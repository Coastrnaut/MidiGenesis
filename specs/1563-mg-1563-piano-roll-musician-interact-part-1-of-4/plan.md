# Implementation Plan: MG-1563 Proposal bar keys, ghost double-click, key audition while busy

**Branch**: `spec/mg-1563-roll-interact` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Three small studio changes in two parts. Part A: two window actions for the MG-3575 proposal bar, and a plain double-click on a ghost note that activates its track. Part B: a key voice mixed into the playing audio stream, so key audition no longer claims the single transport.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (src/gui, src/qt); mg_core unchanged
**Primary Dependencies**:
- AC-1: `MainWindow::showSelectionProposalBar`, `acceptSelectionProposal`, `discardSelectionProposal` (src/gui/mainwindow.cpp:2427-2470); key reference src/gui/shortcut_help.cpp; MG-527 conflict test tests/gui/test_keyboard_action_map.cpp:150.
- AC-2: `LayeredRollWidget::mouseDoubleClickEvent` (src/gui/pianoroll_raster.cpp:444-454), `switchActiveTrack` and `activeTrackChanged` (pianoroll_raster.h:268-270), `modeText()` (h:125), `mg::roll::topDrawnNoteAt` (include/midigenesis/pianoroll/drawlist.h:128), draw tool press path (MG-420).
- AC-4: `KeyAuditioner` (src/gui/key_audition.h/.cpp, MG-520), `PcmSource::readData` (src/qt/playback.cpp:58) pulled by QAudioSink (playback.cpp:166), `TransportService` (include/midigenesis/qt/transport.h, single owner).
**Testing**: `mg_studio_tests` programs: new tests/gui/test_mg1563_proposal_keys.cpp, test_mg1563_ghost_activate.cpp, test_mg1563_key_voice.cpp (globbed by tests/qt/CMakeLists.txt:565), registered with the ledger names next to the pattern at tests/qt/CMakeLists.txt:609-611 (offscreen, TIMEOUT 300).
**Constraints**: no song change from activation or audition; existing MG-520 stop paths unchanged; no plant switch in src.
**Scale/Scope**: part A about 2.5 h, part B about 3.5 h.

## Design

### Part A

1. AC-1: two `QAction`s on the main window, "Accept proposal" (Alt+Shift+A) and "Discard proposal" (Alt+Shift+D), shortcut context window, Their triggers call the same lambdas as the buttons (one shared function each, so the status lines are identical). Tooltips on the buttons name the keys; shortcut_help.cpp gets both rows. The actions stay enabled; with no proposal, accept reports the existing `selection.no_proposal` message (mainwindow.cpp:2460) in the status line, and discard reports that there is no proposal (R2).
2. AC-2: in `mouseDoubleClickEvent`, without modifiers, `topDrawnNoteAt` over the drawn notes of non-active tracks; if found and the track is visible and editable, make it active through the same path as `switchActiveTrack` (emits `activeTrackChanged`, updates mode text); locked or hidden gives a status line. In draw mode the press path skips adding when a ghost note is under the pointer.

### Part B

3. AC-4: a key voice in `PcmSource`: `readData` adds the voice's samples to whatever it outputs (song PCM or silence); the sink starts on a key press when idle. The voice's sound comes from a per-instrument key-sample cache: on press, a cached sample of that pitch (rendered once in the background when the active track's instrument changes, a short note per pitch, cancellable) plays at once; until that pitch is cached, the nearest cached pitch is resampled. `KeyAuditioner` uses the voice instead of `claimAndLoad`; the stop paths call the voice's release (short fade, no stuck note). The 4-second cap stays.

## Constitution Check

- Offline, no provider, no song change; mg_core not touched. PASS
- Plants in tests only. PASS
- Audio claims are test-sink only; real speaker checks stay owner-pending. PASS

## Project Structure

```text
src/gui/mainwindow.cpp, src/gui/shortcut_help.cpp          (A)
src/gui/pianoroll_raster.cpp, src/gui/pianoroll_raster.h   (A)
src/qt/playback.cpp, include/midigenesis/qt/playback.h     (B)
src/gui/key_audition.cpp, src/gui/key_audition.h           (B)
tests/gui/test_mg1563_*.cpp, tests/qt/CMakeLists.txt
```
