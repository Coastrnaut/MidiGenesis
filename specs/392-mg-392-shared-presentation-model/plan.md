# Implementation Plan: MG-392 Shared presentation model

**Branch**: `worktree-agent-ae993ddbb57e86810` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free mg_core module `shell` (`include/midigenesis/shell/`, `src/shell/`) holds the presentation layer that
the Studio 2.0 shell (MG-393..MG-396) builds on, and the studio window gains one instance of it:

- `presentation.h`: `Workspace {Compose, Edit, Arrange, Analyze, History}` (`kWorkspaces`, `workspaceId`,
  `workspaceLabel`, `parseWorkspace`), `Level {Simple, Professional}` (`levelId`, `levelLabel`, `parseLevel`),
  `SongView {revision, serial, const Composition* song, readOnly}` and `PresentationModel`:
  - `Status publish(std::string revision, const Composition* song, bool readOnly)`: null song ->
    `shell.publish.no_song` (view unchanged); same revision, song and readOnly -> no-op; otherwise `serial+1`, notify
    song listeners once.
  - `ViewId attachView(Workspace, std::string name)`, `detachView`, `const SongView& read(ViewId)` (records revision
    and serial read), `std::vector<ViewReport> views()`, `bool allViewsCurrent()`, `std::vector<std::string>
    staleViews()`.
  - View state: `workspace()`, `setWorkspace(Workspace)` (true when changed), `level()`, `setLevel(Level)`,
    `viewSerial()`; separate view-state listeners. Changing view state never touches the song view.
  - `subscribe(SongListener)` / `subscribeView(ViewListener)` / `unsubscribe(token)`; notification iterates over a
    snapshot of tokens so a listener may unsubscribe itself.
- `commands.h`: `CommandSource {Menu, Shortcut, Button, Search, Script}`, `CommandSpec {id, label, needsSong,
  mutatesSong}`, `CommandContext {const SongView& view; CommandSource source}`, `CommandRecord {id, source, revision,
  code}` and `CommandDispatcher(PresentationModel&)`: `add(spec, handler, enabled)` (`shell.command.empty_id`,
  `shell.command.duplicate`), `dispatch(id, source, expectedRevision)` with refusal order unknown -> disabled ->
  no_song -> read_only -> stale, `has`, `isEnabled`, `specs()`, `log()` (bounded 256, oldest dropped).
- GUI: `src/gui/shell_presentation.{h,cpp}` `ShellPresentation : QObject` owns the model and dispatcher, connects
  `StudioDocument::changed` -> `publish(doc->revisionToken(), &doc->comp(), doc->workspaceReadOnly())` and publishes
  once at construction; `dispatch()` wrapper returns Status and shows refusal text. `MainWindow` creates it in
  `build()` (both shells) and the Undo/Redo menu actions call `presentation()->dispatcher().dispatch("actionUndo",
  Menu|Shortcut ...)`; handlers call `doc_->undo()` / `doc_->redo()` (enabled = `canUndo()` / `canRedo()`; disabled is
  a silent refusal exactly as before, where undo on an empty history did nothing).

## Technical Context

C++20, MSVC /W4 /WX, Qt 6 Widgets (GUI adapter only). Module registered in `MG_CORE_MODULES` (src/CMakeLists.txt) so
it builds in the core-only preset. Tests:
- `core.shell_presentation` (tests/core_standalone/shell_presentation_check.cpp): enum tables and parsing; publish
  rules; randomized 2,000 sequences of publish / partial read / workspace-level change over five views, oracle: after
  each full read round all views equal the owner's revision and song pointer, staleViews names exactly the unread views;
  view-state changes never alter the song view; dispatcher refusals for 5 kinds x 5 sources call no handler and return
  identical codes; log bound; duplicate/empty ids; self-unsubscribing listener.
- `test_shell_presentation` (tests/gui): MainWindow (classic default) publishes the document token after edits, undo
  and redo; undo/redo via menu action and via dispatcher give identical song states and are logged with their source;
  attached workspace mode (temporary folder) publishes `w1-...` tokens equal to the document's. RUN_SERIAL (starts the
  studio window).
- Regressions: test_studio, test_keyboard_action_map (undo/redo keys and paths unchanged).

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass (MSVC, CMake presets) |
| II Qt-free, offline core | Pass (`shell` in mg_core, no Qt/network; core-only build) |
| V Test-first | Pass (red-phase log before implementation) |
| VI Honest claims | Pass (automated checks only; no usability claim) |
| Studio 2.0: one owner, no duplicated music | Pass (non-owning reference; MG-327 commit path unchanged) |

## Project Structure

```text
include/midigenesis/shell/presentation.h, include/midigenesis/shell/commands.h
src/shell/presentation.cpp, src/shell/commands.cpp, src/CMakeLists.txt (module list)
src/gui/shell_presentation.{h,cpp}, src/gui/mainwindow.{h,cpp} (create, Undo/Redo via dispatcher)
tests/core_standalone/shell_presentation_check.cpp, tests/shell.cmake, tests/CMakeLists.txt (include)
tests/gui/test_shell_presentation.cpp
docs/round3/research/shared-presentation-model.md; sources S670, S671
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
