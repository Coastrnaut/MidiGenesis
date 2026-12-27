# Implementation Plan: Every page uses the Claude account the person chose

**Branch**: `fix/mg-4286-4287-every-page` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4286-mg-4286-every-page-uses-chosen-account/spec.md`

## Summary

MG-4281 gave the Models panel two answers: why the chosen account cannot be used, and its key at every send. Only the Create page
asks for them. Now the Models panel asks them itself when it hands out a Claude configuration, so Compose, the Composer session,
the status check and the batch follow the rule without a change of their own. Retry asks them at every press. Replace key makes
the stored key the choice, as Connect with a pasted key does since MG-4281.

## Technical Context

**Language/Version**: C++20, MSVC of record; Clang and GCC on the development platforms

**Primary Dependencies**: Qt 6 (Widgets, Core), the account pool and the selection rule of the key-file amendment (MG-169, MG-172),
the chosen account of MG-4281, the status machine of MG-590

**Storage**: existing provider settings (key file path, chosen e-mail address or the Credential Manager token); no new field

**Testing**: CTest, Qt Test offscreen, invented keys made at run time, MOCK adapter behind the real chain, stand-in server on
127.0.0.1 for the batch

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none; no file is read at a request

**Constraints**: the reason is worked out on the window's thread, the key is read at the send on the job's thread; no key and no full
path in any message, log or test output

**Scale/Scope**: `ModelManager` (selection, gate, configuration, two texts), `ProviderStudio` (three texts), Retry's checker and its
wiring, one announcement, the AI settings page (save and Replace key)

## Constitution Check

| Principle | Result |
|---|---|
| II. Offline core | Pass: the status machine stays free of Qt; it gets one text for one failure code |
| III. Safe integrations: secure credentials, no hidden fallback, no automatic switch | Pass: this change removes hidden choices of another key; nothing is sent again |
| V. Honest verification | Pass: red tests in a commit of their own before the fix, planted faults, results only from logs |
| VII. Privacy | Pass: messages name the e-mail address and the file name, never a key or a full path |

Checked again after the design: no change. No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/4286-mg-4286-every-page-uses-chosen-account/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/every-page-account.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/panels.cpp                      the selection keeps no other account; gate and configuration follow the choice
src/gui/provider_studio.cpp             credential line; the notes when results or a stop are refused
src/gui/ai_connection.cpp               Retry's checker: the chosen account or the refusal
src/gui/ai_connection_wiring.h, .cpp    the checker is made anew at every press
include/midigenesis/ai/connection_status.h, src/ai/provider/connection_status.cpp   the announcement of a refusal
src/gui/ai_settings_page.h, .cpp        Replace key chooses the stored key; a save keeps the account choice
src/gui/settings_window.cpp             classic window: the Models panel reads the settings again
tests/support/studio_accounts.h         the studio window with invented accounts (shared with MG-4287)
tests/gui/test_mg4286_every_page_account.cpp
tests/qt/CMakeLists.txt                 named tests backlog.mg_4286.*
```

**Structure Decision**: the rule stays in the Models panel. No page gets a check of its own.

## Complexity Tracking

No violation.
