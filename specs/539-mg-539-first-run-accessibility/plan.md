# Implementation Plan: MG-539 First-run accessibility

**Branch**: worktree branch (spec dir `539-mg-539-first-run-accessibility`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Make the Studio 2.0 first-song journey (MG-394 Simple Compose page) completable with the keyboard only and without
audio: initial focus in the description on a first run, Ctrl+Enter creates, a non-audio next action next to Listen,
a Save button that runs File > Save, a playback-unavailable text state, and a keyboard guide built from the live
MG-527 key map. An automated journey test sends key events only and proves zero pointer events, an offline compose,
and a saved song in both an attached song workspace and an unattached document.

## Technical Context

C++20 /W4 /WX, MSVC, CMake presets, Qt 6 Widgets/Test (offscreen QPA). Qt-free core module `mg_shell`
(`include/midigenesis/shell/simple.h`, `src/shell/simple.cpp`) gains the alternative next action, the playback
unavailable state and the keyboard guide model; the GUI page renders them. No storage format change, no migration,
no network. The compose job runs on the existing JobManager worker; the completed job is applied on the GUI thread as
one document change (unchanged MG-394 path); attached songs commit through the durable workspace (unchanged).

## Design

1. **Core (`mg::shell`, Qt-free)**
   - `NextAction` gains `std::string altId, altLabel` (empty when none). `FirstSongFlow::next()`:
     Created -> primary `listen` "Listen", alternative `edit` "Open in Edit"; Listened -> `edit` (no alternative);
     Created with playback unavailable -> primary `edit` "Open in Edit", alternative `listen` "Try listening again"
     (for a device connected later).
   - `void FirstSongFlow::playbackUnavailable()`: only in Created; sets a flag; `statusText()` then says
     "Playback is not available on this computer right now. The song is created; you can open it in Edit or save
     it." Cleared by `start()`.
   - `struct GuideStep { std::string id, text, key; }`; `std::vector<GuideStep> keyboardGuide(std::string_view
     createKey, std::string_view saveKey, std::string_view helpKey)` (ids `describe`, `create`, `save`, `help`; an
     empty key gives the menu path text instead); `std::string guideText(const std::vector<GuideStep>&)` joins the
     steps into one sentence-per-step paragraph.
   - `bool isFirstRun(std::string_view storedWorkspace)`: true when the stored value is empty.
2. **GUI**
   - `SimpleComposePage`: label `simpleKeyboardGuide` (word wrap, part of the page text) filled from
     `keyboardGuide(...)` with Ctrl+Enter, `w_->keyMap()->find("actionSave")->key` and the F1 reference binding
     (`actionKeyboardReference` from MG-538 when present); `QShortcut` Ctrl+Return and Ctrl+Enter (keypad) with
     `Qt::WidgetShortcut` on the description field -> `create()`; button `simpleAltNext` for the alternative;
     button `simpleSave` "Save song" -> `actionSave` trigger; after Listen, if the transport is not playing ->
     `flow_.playbackUnavailable()`; `focusDescriptionOnShow()` arms a one-shot focus of the description the next time
     the page is shown (deferred to the event loop so the window is visible).
   - `StudioShell::restoreState()`: when `isFirstRun(stored workspace)` the Compose page's description gets focus on
     first show.
   - `MainWindow::setSavePathProvider(std::function<QString()>)`: replaces only `QFileDialog::getSaveFileName` in
     File > Save and the close path (empty answer = cancelled). Save label shows "Saved to <file name>." after a
     successful unattached save.
3. **Tests**
   - Core: new Qt-free check `tests/core_standalone/shell_first_run_check.cpp` (registered in `tests/shell.cmake`) covers the alternative action, the
     playback-unavailable state and text, `keyboardGuide` with present and missing keys, `isFirstRun`.
   - GUI: `tests/gui/test_first_run_accessibility.cpp` (RUN_SERIAL): fresh settings; window shown; event filter on
     the application counts mouse/tablet/touch events; focus is the description; keys typed with QTest on the focus
     widget; Ctrl+Enter starts one job; Created; no playback; Tab order reaches Create, Open in Edit, Save song;
     Ctrl+S saves (attached: committed revision; unattached: injected path, file loads back with the same notes);
     zero pointer events; no QNetworkAccessManager; Ctrl+Enter with an empty description starts nothing; cancelled
     save dialog saves nothing; stored workspace (not first run) does not move focus; every key named in the guide is
     bound to its command; Ctrl+Return is not bound by any window command (no conflict).
4. **Docs**: `docs/round3/ux/keyboard.md` (first-run path, Ctrl+Enter in the description), capability map and UX
   inventory regenerated; research note `docs/round3/research/mg-539-first-run-accessibility.md`; sources from
   S780..S789.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake/Qt 6 only. |
| II Qt-free offline core | Pass: guide/flow logic in `mg::shell` without Qt; journey asserts no network object. |
| V Test-first | Planned: red-phase build/test log before implementation. |
| VI Honest claims | Pass: automated keyboard journey only; owner keyboard/Narrator pass stays pending (W7, MG-540). |
| VII Provenance/privacy | Pass: sources recorded; nothing leaves the machine. |
| Studio 2.0 human control | Pass: no automatic composition; saves only on the person's command. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/shell/simple.h      (alt action, playback unavailable, guide, isFirstRun)
src/shell/simple.cpp
src/gui/simple_compose_page.{h,cpp}     (guide label, Ctrl+Enter, alt next, Save song, first-run focus)
src/gui/studio_shell.cpp                (first-run detection)
src/gui/mainwindow.{h,cpp}              (save path provider, saved file name)
tests/core_standalone/shell_first_run_check.cpp, tests/shell.cmake
tests/gui/test_first_run_accessibility.cpp
tests/CMakeLists.txt
docs/round3/ux/keyboard.md, docs/round3/ux/first-run-accessibility.md
```
