# Implementation Plan: MG-2478 Hear each conflict on its own before merging

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function builds, for one conflict row of a staged merge, a small song per side (base, current, incoming) holding only that row's notes, plus the bars to loop. The merge dialog gets "Hear this conflict", "Compare with base" and an embedded A/B panel driving its own `AbAuditionController` on the window's transport. Auditions write nothing; the merge path is unchanged.

## Technical Context

**Language/Version**: C++20; core part Qt-free (mg_core), GUI part Qt 6 Widgets
**Primary Dependencies**: `ws::StagedMerge` / `MergeConflict` / `MergeValue` (include/midigenesis/workspace/selective_merge.h:43-98: `base`, `current`, `incoming` envelopes with the merged song's numbers), `ws::conflictRows` / `ConflictRow::key` (merge_conflicts.h), `AbAuditionController` (src/gui/ab_audition_controller.h: `load`, `setSideLabels`, `setStartBar`, `setLoopRegion` with 1-based inclusive bars as `transport::LoopRegion`, loop_region.h:19-25; `cancel`), `TimeMap::tickToBar` (core/time.h:83)
**Testing**: Qt-free check in tests/core_standalone (registered in tests/workspace_alternatives.cmake like core.workspace_merge_conflicts_standalone, lines 50-54); Qt Test offscreen in tests/gui/test_studio_merge.cpp with `qt::TransportService t(false)` (as tests/gui/test_finding_audition.cpp:152)
**Constraints**: mg_core stays Qt-free; no provider; no writes from an audition
**Scale/Scope**: about 3 h; no split proposed (core part and GUI part could split if needed)

## Design

### Core (src/workspace/merge_conflicts.cpp, include/midigenesis/workspace/merge_conflicts.h)

```text
struct ConflictAuditionSide { Composition song; bool absent = false; int notes = 0; };
struct ConflictAudition { std::string key; ConflictAuditionSide base, current, incoming; int fromBar = 1, toBar = 1; };  // 1-based, inclusive
Result<ConflictAudition> conflictAudition(const StagedMerge& staged, const std::string& key);
```

- Errors: `ws.merge.audition_key` (no conflict with that key), `ws.merge.audition_none` (kind Chord, Section, Constraint or Plan: "This conflict has no notes to hear.").
- Note row: for each side, copy that side's envelope score (`staged.base/current/incoming.score`), keep only the track `value.noteTrack` and in it only `*value.note`; absent on a side (no note, or its track missing) = the header of the track from a side that has it, with no notes, `absent = true`.
- Track row: for each side, keep only the track with id `identity` and all its notes from that side's envelope; absent = header from another side, no notes.
- Every side keeps the song's tempo, metre and key, so ticks match across sides. Bars: over all present notes of all sides, from `tickToBar(min start).bar + 1` to `tickToBar(max end - 1).bar + 1` on the current song's time map.
- Pure: never changes `staged`.

### GUI (src/gui/merge_dialog.h/.cpp)

- `void enableAudition(qt::TransportService*, qt::MidiOutputService*, std::function<void()> beforeLoad)` creates `ab_ = new AbAuditionController(transport, midi, this)` and `ab_->setBeforeLoad(beforeLoad)`, and under the table a row of dialog-owned controls: `QPushButton` "&Hear this conflict" (`mergeHearConflict`), "Pla&y / pause" (`mergeAuditionPlay`, `ab_->play()`/`pause()`), "S&witch sides" (`mergeAuditionSwitch`, `ab_->toggle()`), "St&op" (`mergeAuditionStop`, `ab_->stop()`), `QCheckBox` "Compare with b&ase" (`mergeCompareBase`) and a `QLabel` `mergeAuditionStatus` showing `ab_->describe()`. The full `AbAuditionPanel` is not embedded: its letters (&Stop, &Play, Loop fro&m) clash with the dialog's (&Scope, &Prepare, &Merge). The dialog's letters stay unique: f, S, b, T, P, M (existing) and H, y, w, o, a (new). No menu or shortcut changes, so keyboard.md and the menu-letter checks are not touched. Without `enableAudition` (old callers, tests of MG-385) nothing is added.
- `bool hearSelected()`: row = `table_->currentRow()`; `conflictAudition(*staged_, rows_[row].key)`; on `audition_none` the status shows the message and nothing loads; else A = current (or base when the box is ticked), B = incoming; `ab_->load(A.song, B.song, {}, idA, idB)`; `setSideLabels("current"|"base" + absent suffix, "incoming" + absent suffix)`, suffix " (absent in <side>)"; `setStartBar(fromBar)`; `setLoopRegion(fromBar, toBar, 0, 0)` for in-app output (external output has no loop, research R3). Loads paused.
- Toggling the box while loaded reloads with the other A side (same bars).
- `table_->currentCellChanged` to another row, `mergeNow()`, and an override of `QDialog::done(int)` call `ab_->cancel()`.
- Test hook: `AbAuditionController* audition() const`.

### Window (src/gui/mainwindow.cpp:952-958, src/gui/studio_shell.h/.cpp)

- The merge action calls `dlg.enableAudition(transport_, midiOutput_, [this] { if (shell_) shell_->cancelAuditions(); })`.
- New `StudioShell::cancelAuditions()` cancels `findingAb_` and `compare_->abController()` when loaded (the pattern of studio_shell.cpp:1452-1453).

### Song kinds and edit path

- Song workspace only: the merge action refuses without a workspace (mainwindow.cpp:953-955). Classic `.mgproj`: unchanged.
- Auditions use no edit path. The merge still commits only through `StudioDocument::commitMerge` (the workspace service, the person's compare-and-commit). `roll::applyEdit` is not involved.

## Constitution Check

- Qt-free core: the new function is in mg_core with no Qt. PASS
- Offline, no provider, no spend; mocks never count as real models (none used). PASS
- Locks and approvals: auditions write nothing; locked rows still allow keep current only. PASS
- Stored songs replay unchanged: no stored format changes. PASS
- No metric rows, nothing the CHART reads. PASS
- Accessibility: keyboard reach, accessible names, side names in words. PASS

## Project Structure

```text
include/midigenesis/workspace/merge_conflicts.h, src/workspace/merge_conflicts.cpp   # conflictAudition
src/gui/merge_dialog.h/.cpp                                                         # audition controls
src/gui/mainwindow.cpp, src/gui/studio_shell.h/.cpp                                 # enableAudition, cancelAuditions
tests/core_standalone/merge_conflict_audition_check.cpp, tests/workspace_alternatives.cmake
tests/gui/test_studio_merge.cpp, tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
