# Implementation Plan: A lost or damaged protective setting is never read as permission

**Lead decision 2026-12-23 (gate MG-1807, trial 3)**: 39 of 39 planted faults were caught (C:/GIT/MidiGenesis-tmp/mg4379-work/logs/plant-*.log), and every one of the 54 cases of MG-4379 and MG-4396 was red with a plant; that replaces the red runs on the old code. The green run is trial 3 (9aa95966ed).

**Branch**: `feat/mg-4379-lost-setting-is-no-permission` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4379-mg-4379-lost-setting-is-no-permission/spec.md`

## Summary

The rule sits where the settings are read, not at each sender. `loadNetworkSettings`, `networkModeStored` and the two live sources of
`netpolicy.cpp` know a lost mode; `loadStudioProviderPrefs` names lost limits and the lost payload choice, and the limits carry that name
into the budget layer, which every paid way passes. One new unit, `usersettings`, opens the person's settings for the whole studio: it
copies a damaged text file, tells the person, and only then lets Qt write the file anew with the marks. The pages get one note and one
button. State on 2026-12-23: tests (fa736a393b) and code (dda768a3fd) are written; the first independent reading said "not yet"; the section
"Repair after the first reading" below says what changes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6.11.1 (QtCore for the rule, Widgets for the pages); no new dependency

**Storage**: the person's settings: a text file (tests, `settingsFile`, Linux), the registry (Windows), a property list (macOS)

**Testing**: Qt Test in `mg_qt_tests` and `mg_studio_tests`, one CTest name for each case (`backlog.mg_4379.*`), and
`critique_local_ws_check` for the command line

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop program with a command line

**Performance Goals**: opening the settings reads the text file once more; no noticeable delay (a few kilobytes). The watch over a running
Claude Code program reads it every 250 ms, as it reads the settings today

**Constraints**: the core stays free of Qt; no network and no provider in any test; never the person's settings in a test

**Scale/Scope**: 46 places that open the settings, 4 readers of the mode, 3 limits, 1 payload choice

## Constitution Check

| Rule | Result |
|---|---|
| Core never links Qt | Kept: `BudgetLimits` gets one text field; everything with Qt is in `src/qt` and `src/gui` |
| Offline by default, no silent fallback, no resend, no silent switch | Kept and made stricter; a refusal sends nothing and is said |
| Credentials never in settings or logs | Kept: marks hold names only; the copy holds what the settings file held and stays beside it |
| Save before send | Not touched |
| Specs, tests, evidence | Tests first; every row must be red on the old code before a box is ticked; plants for each row |
| No Python tooling | None added |

No violation. After the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4379-mg-4379-lost-setting-is-no-permission/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/reading-rules.md      # values, marks, texts, who reads what, merge with MG-4318
└── checklists/requirements.md, protection.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/usersettings.h, src/qt/usersettings.cpp      # new: open, copy, tell, write anew, stand-in
include/midigenesis/qt/netpolicy.h, src/qt/netpolicy.cpp            # lost mode, marks, live sources
include/midigenesis/qt/studioprefs.h, src/qt/studioprefs.cpp        # lost limits and payload choice, retention after damage
include/midigenesis/qt/offline_watch.h, cli_studio_route.h, src/qt/cli_studio_route.cpp   # hold for Claude Code and its text
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp, src/ai/provider/batch_route.cpp  # refusal of a paid request
src/qt/provider_factory.cpp                                         # clears the refusal for a destination that costs nothing
src/gui/panels.cpp, provider_studio.*, mainwindow.*, ai_connection.cpp, ai_connection_wiring.cpp   # notes, button, notices
src/gui/*.cpp, src/qt/consent.cpp, claude_connect_service.cpp, provider_parameters.cpp    # openers only
src/gui/ai_song_flow.cpp, src/orchestration/roles/role.cpp                                 # the refusal in words on two more pages
tests/support/mg4379_stores.h, studio_accounts.h
tests/qt/test_mg4379_lost_network_mode.cpp, test_mg4379_lost_limits.cpp
tests/gui/test_mg4379_lost_settings_window.cpp, test_mg4379_damaged_settings_file.cpp, test_mg4379_every_paid_way.cpp
tests/cli/studio/critique/critique_local_ws_check.cpp
docs/guides/ai-composer.md, privacy-security.md, docs/cli/README.md
# repair after the first reading, besides the files above:
include/midigenesis/workspace/backup_schedule.h, src/workspace/backup_schedule.cpp        # a policy that deletes nothing
tests/qt/test_mg4379_cut_settings_file.cpp                                                # the cut file, both stores
tests/core_standalone/workspace_backup_schedule_check.cpp                                 # no backup is deleted
```

**Structure Decision**: the rule is in the Qt layer below the window, so MG-4318 (pages that re-read before each save) and later pages
keep it without knowing it.

## Repair after the first reading

| Fault found by the reader | Change |
|---|---|
| 1. A cut file counts as "never set" | The text check also wants an end of the last line and no zero byte (FR-014). The record of what was stored (FR-015) is written by `saveNetworkSettings`, `saveStudioProviderPrefs` and the normal close, read by `networkModeLost`, `loadStudioProviderPrefs` and `backupSettingsLost`, and put back by the undo of a connection |
| 2. Damage met at the close is never told | `writeAnew` stores the copy's name unless the person was told already; it is removed once a message was shown. A closing window shows nothing, so the next start does |
| 3. The warning becomes an information | The status bar text comes first, the warning after it (both have the same key, the later one stays) |
| 4. The AI verbs name "no cost limit" for a lost limit | `buildVerbApiRoute` refuses with the text of the other paid ways before a route exists |
| 5. The last resort is not strict | The settings used then have a name of their own that the shared state knows; the text check says "damaged" for it, so every loader is strict; they cannot be written |
| 6. Song backups | `backup` joins the marks; `BackupPolicy::deleteNothing` keeps every backup while the mark is there |

Order of writing: the record before the settings themselves. If the program stops between the two, the record names something that is not
there, and the reading is strict. The other order would leave a gap.

## Complexity Tracking

No violation to justify.
