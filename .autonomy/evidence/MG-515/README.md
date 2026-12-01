# MG-515 Instrument browser: evidence

Worktree agent run, 2026-11-30, on top of MG-514 (commit 71a5ab1).

- `red-phase-build.log`: `test_instrument_browser` failed to compile (C1083, `midigenesis/export/instrument_browser.h` missing). The unit test, the GUI test and the core check were written first. The GUI suite was renamed `test_instrument_browser_panel` after a CMake target-name clash with the unit suite (shown in the first configure attempt in the log).
- `red-phase-buffering.log`: a second red phase. The new `stopLeavesNoBufferedAudio` test in `test_transport_service`, and the play-out step of `test_instrument_browser_panel`, failed with the existing `PcmSource` (opened buffered). QIODevice read-ahead kept up to about 16 KB of stale samples of the stopped material, which could sound after a stop or reload. `PcmSource` is now opened `Unbuffered` (`src/qt/playback.cpp`). Both tests pass after the fix.
- `configure.log`, `build-release.log`: Release build (/W4 /WX), with no warnings or errors.
- `ctest-release-targeted.log`: 61/61 passed. It covers:
  - `test_instrument_browser` (catalogue, search counts, silent render tails, refusals, set rules)
  - `core.instrument_browser_standalone`
  - `test_instrument_browser_panel` (dock, action and accessible names; 21 rapid auditions keep one-note duration; stop, play-out and preemption give silence; main Play notifies the browser; the browser's stop never stops the song; one undo step with exact undo/redo; drum and locked refusals; song invalidated)
  - the transport, playback, preview, studio and workbench suites
  - all `ux.*`, `governance.*` and `docs.*` tests
- The UX inventory was regenerated (189 controls, 15 docks, 24 actions). The capability map has 13 new rows. `scripts/ux_gui_inventory.py` learned the `named()` helper of `instrument_browser.cpp`.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset.
- `arch-check.log`, `research-check.log`: clean. S484 was added, and S151 and S482 now also inform MG-515.

Workspace seam: "Set track instrument" is one `StudioDocument::apply` step (undo/redo, saved with the project, invalidating the song audio). The MG-327 workspace bridge will commit the same mutation as one revision (commented in `src/gui/instrument_browser.cpp`). No workspace code was added.

Known pre-existing difference (not changed): the older track panel program spin box (`TrackPanel`, `edit::setTrackProgram`) does not check track locks. The browser and the MG-294 preview do.

No speaker or listening evidence is claimed. Auditions in tests are logical playback.
