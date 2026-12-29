# Implementation Plan: Settings say when they were not saved (MG-4853)

**Branch**: `feat/mg-4858-4853-guards-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The three savers (network, provider, studio preferences) write through one function that tests first whether the settings can be written and puts everything back
when the write fails. They return what happened. After a failure the stricter values are kept in the running program, per settings file, and the loaders apply
them, so every window and every request follows them without a change of its own.

## Technical Context

**Language/Version**: C++20, Qt 6 (src/qt, src/gui). mg_core is not touched.
**Primary Dependencies**: none new.
**Storage**: the person's settings as today; no new key. Values in force are kept in memory only.
**Testing**: `qt` test `test_settings_not_saved` (savers, loaders, connect), GUI test `test_mg4853_settings_not_saved` (offscreen window, read-only settings file); plants outside the repository.
**Target Platform**: Windows, Linux, macOS.
**Constraints**: settings that can be written are stored byte for byte as before; no test touches the person's settings.

## Constitution Check

- Offline default, consent and spending rules: only stricter; no new connection, no resend. PASS.
- Qt-free core: no change in mg_core. PASS.
- Privacy: the message names settings and their values, on the page only; nothing is logged. PASS.

## Design

1. `settings_save.h/.cpp`: `SettingsSave` (stored, lines, others, text), the last result per file and group, `settingsNotSavedText()` for the pages,
   `storeHeldSettings()` (FR-006: after a save that worked, the groups that were not stored are stored as they are in force).
2. `storeOrPutBack()` in usersettings.cpp: `isWritable()` and, for a text file, a new temporary file in its folder (Qt replaces the file through one). Only then the
   write; when it fails, the changed keys and the record "ever stored" (MG-4379) are put back, so that no later write of another setting stores them (FR-005).
3. Each loader is split into reading the stored values and applying the values in force; each saver compares stored, wanted and in force (data-model.md).
4. `ProviderParameterStore::save` stores the provider limits first and its own lines only after that; an unsaved lower session token budget holds in `current()`.
5. Connecting: each step's result is checked before the next, the network mode last. When going back fails too, the earlier network and provider settings are kept as
   values in force (FR-008).
6. `migrateProviderSettings()` erases through `storeOrPutBack()` and reports how many keys are still there (FR-009).
7. Pages: one line on the Models page and one in the Provider studio; AI settings uses its status lines. After a failed save each page reads the values in force.
8. Transcripts: an unsaved retention deletes nothing; an answer that was not stored is asked again.

## Same place, other ids

MG-4735 (613c30a961) changes other lines of panels.cpp, provider_studio.cpp, provider_parameters.cpp and studioprefs.cpp. MG-4379 stays as it is: a lost value stays lost
until it is stored again. MG-4173, MG-4318: unchanged where settings can be written.

## Project Structure

```text
include/midigenesis/qt/settings_save.h, src/qt/settings_save.cpp          new
include/midigenesis/qt/usersettings.h, src/qt/usersettings.cpp            storeOrPutBack
src/qt/netpolicy.cpp, src/qt/providersettings.cpp, src/qt/studioprefs.cpp loaders and savers
src/qt/provider_parameters.cpp, src/qt/claude_connect_service.cpp         parameters, connecting Claude
src/gui/panels.cpp, src/gui/provider_studio.cpp, src/gui/ai_settings_page.cpp, src/gui/ai_connection.cpp
tests/qt/test_settings_not_saved.cpp, tests/gui/test_mg4853_settings_not_saved.cpp
```

## Complexity Tracking

None.
