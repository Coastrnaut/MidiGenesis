# Implementation Plan: MG-586 Start screen

**Branch**: `586-mg-586-start-screen` (agent worktree branch) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/586-mg-586-start-screen/spec.md`

## Summary

A window-modal start dialog over the Studio 2.0 window: Compose with AI (recommended, default focus), Compose offline,
Open recent (up to 8 songs), Don't show again, Close, and a connection state label. The AI choice runs a replaceable
`AiConnectionFlow` (seam for MG-587/589; default "not available"); offline uses the MG-585 `OnlineOfferPolicy` and its
announcement. Qt-free rules (when to show, recent list codec, items, state words, action journey) live in `mg_core`
(`src/shell`); the dialog and the seam live in `src/gui`. A keyboard-only GUI test counts actions to the composing state.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX); Qt 6 Widgets for the dialog

**Primary Dependencies**: `mg_core` (`mg::shell` start-screen rules, `mg::ai::OnlineOfferPolicy` from MG-585), `mg_gui`
(StudioShell, MainWindow, StudioDocument, SimpleComposePage), MG-403 token palette (application palette)

**Storage**: per-user QSettings keys `ui/startScreen/dontShowAgain`, `ui/startScreen/recent`, and the MG-585
`ai/onlineOffer/choice`; no workspace data

**Testing**: Qt-free `core_standalone/shell_start_screen_check.cpp` (core preset), QtTest `tests/gui/test_start_screen.cpp`
(offscreen, serial), MG-585 pre-acceptance probe with the screen shown, `ux.capability_map` and the existing shell tests

**Target Platform**: Windows x64

**Project Type**: desktop application

**Performance Goals**: none (no timing benchmarks, lead rule)

**Constraints**: the dialog contacts nothing; no fixed colours; keyboard and screen-reader access; classic shell unchanged

**Scale/Scope**: 1 dialog, 1 menu command, 3 primary choices, recent list of 8

## Constitution Check

| Principle | Status |
|---|---|
| II Offline core | Pass: offline composing stays one action away; core rules are Qt-free. |
| III (2.2.0) Online-offer default | Pass: AI offered first; the dialog contacts nothing; contact happens only inside a connection flow after the policy allows it; failures are announced. |
| V Test-first | Pass: red logs before implementation. |
| VI Honest claims | Pass: mocks labelled; no usability claim from automation (action count is a measured automation, not user research). |
| Studio 2.0 rules | Pass: accessible keyboard paths; preferences only, no song mutation; reopening never contacts a provider. |

Post-design re-check: unchanged.

## Project Structure

```text
include/midigenesis/shell/start_screen.h   # Qt-free rules (mg_core)
src/shell/start_screen.cpp
src/gui/ai_connection_flow.h/.cpp          # seam: AiConnectionFlow, ConnectionOutcome, UnavailableConnectionFlow
src/gui/start_screen.h/.cpp                # StartScreenDialog
src/gui/studio_shell.h/.cpp                # owns policy + flow; File > Start screen...; launch hook; recent recording
src/gui/main.cpp                           # launch hook; --smoke-offer-pending shows the screen
tests/core_standalone/shell_start_screen_check.cpp
tests/gui/test_start_screen.cpp
tests/round4_online.cmake                  # registration (+ RUN_SERIAL for the GUI test)
docs/round3/ux/capability-map.md           # rows for the new named objects
```

**Structure Decision**: dialog over the shell (clarification 1) so that MG-584's tab reorganisation and this feature
touch different code; StudioShell changes are small additive hooks.

## Design

- **Launch**: `main.cpp` calls `StudioShell::showStartScreenOnLaunch(smoke)` after `MainWindow::launch`. It shows the
  dialog when `shouldShowStartScreen({songOpen, dontShowAgain, smoke})` is true. `songOpen` = document attached to a
  workspace or has a project path. `--smoke-offer-pending` opens the dialog explicitly (offer pending) so the MG-585
  probe covers the start screen.
- **AI path**: dialog -> `AiConnectionFlow::start(parent, policy, done)`. The flow must call `policy.accept(target)`
  before it contacts anything and returns `ConnectionOutcome` {Connected | Cancelled | Failed(reason)}. Connected ->
  `policy.connected()` (accepting the outcome's target first when the flow did not), store choice `ai`, go to composing
  state. Failed -> `policy.fallback(reason)`, show the announcement, focus Compose offline. Cancelled -> nothing.
- **Offline path**: `policy.chooseOffline()`, store `offline`, show the announcement in the status bar, composing state.
- **Composing state**: dialog accepted, `switchTo(Compose)`, description field focused (`SimpleComposePage::promptEdit`).
- **Recent**: StudioShell records the document location on `projectOpened` (workspace folder or project path) into
  `RecentSongs` and stores it; opening an entry uses `StudioDocument::attachWorkspace(dir)` for folders and
  `MainWindow::openProject(path)` for `.mgproj` files.
- **Threading**: GUI thread only; the flow may finish asynchronously (queued callback); no workspace transaction (only
  preferences).
- **Data migration**: none (new keys; absent = defaults: show the screen, empty recent list, offer undecided).
- **Accessibility**: every control has objectName, accessibleName and accessibleDescription; tab order AI, offline,
  recent list, Open, Don't show again, Close; mnemonics Alt+A / Alt+O / Alt+R; the recommended marker is text in the
  button label ("Compose with AI (recommended)"); the state label has an accessible name "Connection state".
- **Theme**: no style sheet; colours from the application token palette (MG-403/MG-533); test compares the dialog
  palette with `tokenPalette(theme)` for light, dark and high contrast.

## Tests (fixture / oracle)

- Core: show/hide table (8 combinations), `parseDontShow`, RecentSongs (dedupe case-insensitively, newest first, cap 8,
  codec round trip, damaged lines dropped, names from the last path part for `\` and `/`), item order and labels,
  connection state words for every OfferMode (no percentage, never "connected" unless Connected), ActionJourney counts.
- GUI: launch shows/hides; keyboard-only journeys counted (AI with labelled mock flow: 2 actions; offline: 2 with Tab+Enter,
  1 with Alt+O); failure and not-available announce; cancel changes nothing; Escape records nothing; don't show again
  stored and respected, File > Start screen... reopens; recent open of a real temporary workspace and missing entry
  disabled; recent recorded on project open; accessible names for 100% of controls; tab order; palette per theme; no
  network object created.

## Complexity Tracking

None.
