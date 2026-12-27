# Implementation Plan: A settings page changes only what the person changed there

**Branch**: `fix/mg-4318-settings-pages-keep-newer-values` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4318-mg-4318-settings-pages-keep-newer-values/spec.md`

## Summary

Four pages store a whole block of settings from a copy they read earlier: AI settings, the Models panel, the provider parameters and
the Provider studio. Each gets one small step that all its saves go through: read the stored settings, change the setting the person
changed, store, show. No new store and no new setting. After the independent reading two lines of text were added: one says that typed
prices are not applied, one holds the message about the pinned model. After the second reading a value that is chosen or typed again is
stored too (FR-014), and the guide gets its sentences here. The table of all writers is in [research.md](research.md).

## Technical Context

**Language/Version**: C++20, MSVC of record; Clang and GCC on the development platforms

**Primary Dependencies**: Qt 6 (Widgets, Core); the existing load and save functions of the settings groups

**Storage**: the existing per-user settings (`providers/*`, `network/*`, `studio/*`, `providers/parameters/*`); no new key, no migration

**Testing**: CTest, Qt Test offscreen, the studio window of `tests/support/studio_accounts.h` with invented keys and a MOCK adapter; a
second program is played by writing the same settings file

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none; one read of a small file at each press

**Constraints**: a field the person is typing in is not reset in between; no key in any message; no request is sent by a save

**Scale/Scope**: `AiSettingsPage`, `ModelManager`, `ProviderStudio`, `ProviderParametersPanel` with `ProviderParameterStore`, and 2
connections (Settings window, Connect window)

## Constitution Check

| Principle | Result |
|---|---|
| II. Offline core | Pass: only the Qt service and window layers change |
| III. Safe integrations: limits, no hidden change | Pass: this removes a hidden rise of a limit and a hidden return of a provider or network mode |
| V. Honest verification | Pass: red tests in a commit of their own before the fix, planted faults, results only from logs |
| VII. Privacy | Pass: no key in a message or test output; Detect no longer goes past the consent for this computer |

Checked again after the design: no change. No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/4318-mg-4318-settings-pages-keep-newer-values/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/what-a-save-changes.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/ai_settings_page.h, .cpp            one save from the stored settings for all five actions
src/gui/panels.h, .cpp                      the Models panel: provider and network changes from the stored settings
src/gui/provider_studio.h, .cpp             one change from the stored settings for all controls
include/midigenesis/qt/provider_parameters.h, src/qt/provider_parameters.cpp   apply only the changed parameters
src/gui/provider_parameters_panel.h, .cpp   which editors the person changed
src/gui/settings_window.cpp, src/gui/ai_connection.cpp   the Models panel reads the limits again after Apply or Reset
src/gui/ai_connection_wiring.cpp, settings_window.cpp   AI settings shows the receiver again when the Models panel changes
src/gui/typed_again.h                       tells a page that a number was typed that the field shows already
docs/guides/ai-composer.md                  what happens when two windows or programs change a setting
tests/gui/test_mg4318_settings_keep_newer.cpp
tests/qt/CMakeLists.txt                     named tests backlog.mg_4318.*
```

**Structure Decision**: each page keeps its copy for display. Only the save changes. A shared class over the four settings groups would
be larger than the four small steps and would touch every reader.

## Public pages

`docs/guides/ai-composer.md` names it since the second reading, in the section about the AI settings page: the last choice counts, for that
setting only, also when the page shows the value already. Pages that describe these controls:

| Page | Passage | Change |
|---|---|---|
| `docs/guides/ai-composer.md`, Advanced parameters | "You can change any value ... Then press **Apply**." "**Reset to automatic** removes your settings." | One sentence could follow: Apply changes only the values you changed; a lower limit from the Models panel stays; Reset sets the limits too |
| `docs/guides/ai-composer.md`, AI settings page (MG-591) | "*Remove local connection* clears these settings"; "applies the detected model and its parameters" | One sentence could follow: an output limit you changed meanwhile stays |
| `docs/guides/privacy-security.md` | names the Models panel's caching and batch switches | none |

The sentences above are open for the documentation branch; the new passage is part of this feature.

## Complexity Tracking

No violation.
