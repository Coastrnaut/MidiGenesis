# Tasks: MG-586 Start screen

**Input**: Design documents from `specs/586-mg-586-start-screen/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/start-screen.md, quickstart.md; MG-585 policy

**Tests**: Required (test-first, red logs under `.autonomy/evidence/MG-586/`).

## Phase 1: Setup

- [X] T001 Register `core.shell_start_screen` (core_standalone check) and `RUN_SERIAL`/`TIMEOUT 300` for `test_start_screen` (guarded by `if(TEST test_start_screen)`) in `tests/round4_online.cmake`
- [X] T002 Create evidence folder `.autonomy/evidence/MG-586/`

## Phase 2: Foundational

- [X] T003 Declare the Qt-free contract in `include/midigenesis/shell/start_screen.h` (keys `ui/startScreen/dontShowAgain`, `ui/startScreen/recent`, `kMaxRecentSongs = 8`, `kMaxActionsToCompose = 3`, StartScreenContext, RecentSongs, StartItem, connectionStateText, ActionJourney) with stub bodies in `src/shell/start_screen.cpp`
- [X] T004 Declare the seam in `src/gui/ai_connection_flow.h` (ConnectionOutcome, AiConnectionFlow, makeUnavailableConnectionFlow) and the dialog interface in `src/gui/start_screen.h` (object names `startScreen`, `startComposeAi`, `startComposeOffline`, `startRecentList`, `startOpenRecent`, `startDontShow`, `startClose`, `startConnectionState`, `startAnnouncement`) with stub bodies; add StudioShell declarations (`setConnectionFlow`, `connectionFlow`, `onlineOffer`, `openStartScreen`, `startScreen`, `showStartScreenOnLaunch`, `recentSongs`) in `src/gui/studio_shell.h`

## Phase 3: User Story 1 - AI path in at most 3 actions (P1)

- [X] T005 [P] [US1] Write `tests/core_standalone/shell_start_screen_check.cpp`: show table (8 combinations; show iff `!songOpen && !dontShowAgain && !smoke`), item order/labels/mnemonics (compose_ai recommended first), connection words per OfferMode (no "%", "Connected" only for Connected, "(mock)" for mocks), ActionJourney counting
- [X] T006 [P] [US1] Write `tests/gui/test_start_screen.cpp` launch + AI journey: no song, no preference -> dialog shown with `startComposeAi` focused and "(recommended)" in its text; keyboard-only Enter on AI with a labelled mock flow that accepts a mock target and needs one confirm -> composing state (dialog closed, Compose workspace, `simplePrompt` focused) in <= 3 counted actions, 0 pointer events; policy Connected; choice stored `ai`; no QNetworkAccessManager created
- [X] T007 [US1] Record red logs (core check and GUI test against the stubs)
- [X] T008 [US1] Implement `src/shell/start_screen.cpp` rules
- [X] T009 [US1] Implement `src/gui/ai_connection_flow.cpp` (unavailable flow: Failed(NotConfigured), contacts nothing) and `src/gui/start_screen.cpp` (layout, mnemonics Alt+A/Alt+O/Alt+R, tab order, accessible names/descriptions, connection state label, AI path handling of Connected/Cancelled/Failed)
- [X] T010 [US1] Integrate in `src/gui/studio_shell.cpp`: own `OnlineOfferPolicy` (from the MG-585 store) and the flow (default unavailable), `showStartScreenOnLaunch(smoke)` (song open = attached or project path), composing-state transition; call it from `src/gui/main.cpp`; `--smoke-offer-pending` opens the screen and prints the shell policy's state line

## Phase 4: User Story 2 - Offline in one action, announced fallback (P1)

- [X] T011 [P] [US2] Extend `tests/gui/test_start_screen.cpp`: Alt+O reaches composing in 1 action, Tab+Enter in 2; announcement (`declined`) shown in the status bar; choice stored `offline`; failing mock flow -> dialog stays, `startAnnouncement` shows the connection_failed message, focus on Compose offline; no flow registered -> not_configured announcement; cancelled mock -> nothing announced, policy Offered
- [X] T012 [US2] Implement offline and failure handling in `src/gui/start_screen.cpp`

## Phase 5: User Story 3 - Open recent (P2)

- [X] T013 [P] [US3] Extend `shell_start_screen_check.cpp`: RecentSongs add/dedupe case-insensitive/newest first/cap 8, codec round trip, damaged lines (blank, > 1024 chars, control characters) dropped, names for `\` and `/` paths
- [X] T014 [P] [US3] Extend `test_start_screen.cpp`: seeded recent list with a real temporary workspace folder opens it (document attached, dialog closed); missing entry disables `startOpenRecent` and says "missing"; empty list says there are no recent songs; attaching a workspace records it at the front of `ui/startScreen/recent`
- [X] T015 [US3] Implement recent list UI in `src/gui/start_screen.cpp` and recording on `projectOpened` in `src/gui/studio_shell.cpp`

## Phase 6: User Story 4 - Accessible and remembered (P2)

- [X] T016 [P] [US4] Extend `test_start_screen.cpp`: every named control has non-empty accessibleName; Tab order AI -> offline -> recent list -> Open -> Don't show again -> Close; Escape closes, records nothing, policy Offered; "Don't show again" stored `true`, next window with no song does not show the screen, `actionStartScreen` (File > Start screen...) opens it; song open at launch -> not shown; smoke -> not shown; dialog has no style sheet and its palette equals `tokenPalette` for light, dark, high-contrast
- [X] T017 [US4] Implement `actionStartScreen` in `StudioShell::installMenus` (File menu) and the preference handling
- [X] T018 [US4] Add rows for the new named objects to `docs/round3/ux/capability-map.md`

## Phase 7: Polish & verification

- [X] T019 Release build and core-only Release build (-j 6), /W4 /WX clean
- [X] T020 Run `core.shell_start_screen` (core preset and Release), `test_start_screen`, `release.offline_pre_acceptance`, `ux.capability_map`, `test_first_run_accessibility`, `test_simple_mode`, `test_shell_parity`, `core.shell_` checks; save green logs in `.autonomy/evidence/MG-586/`
- [X] T021 Document the start screen in `docs/guides/ai-composer.md` (one paragraph, keys, seam) and keep `online offer docs` green
- [X] T022 Commit MG-586 (scoped)

## Optional real validation (not automated, not claimed)

- A real connection through MG-587/589 flows once they are merged; a human usability check of the 3-action path.

## Dependencies

Setup -> Foundational -> US1 -> US2 (same dialog file) -> US3 -> US4 -> Polish. Core tests (T005, T013) are independent
of the GUI tests.

## Parallel examples

T005 with T006; T013 with T014.

## Implementation strategy

MVP = US1 + US2 (both paths to composing). Then recent (US3) and persistence/accessibility polish (US4).

## Phase 8: Convergence

- [X] T023 Run `core.shell_start_screen` and the `core.shell_*` regressions in the core-only Release preset and record the log in `.autonomy/evidence/MG-586/` per plan: core preset (partial)
