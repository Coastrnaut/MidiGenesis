# Tasks: Hand off from the failure notice to offline work (MG-1289)

**Input**: spec.md, plan.md, data-model.md, contracts/notice-handoff.md, quickstart.md
**Tests**: requested by the acceptance (`backlog.cap_0003.ac01_fail_middle_role_handoff_offline` and the offscreen checks).

## Phase 1: Setup

- [X] T001 Register `notice_handoff_offline_check` (mg_core_tests, links mg_core) as CTest `backlog.cap_0003.ac01_fail_middle_role_handoff_offline` (PASS_REGULAR_EXPRESSION "notice_handoff_offline_check: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `std::optional<HandoffScope> handoffScopeForOffer(const OfflineFallbackOffer&)` ({session, role "" = every role, keys {}}; nullopt without a session) in include/midigenesis/orchestration/offline_fallback.h and src/orchestration/offline_fallback.cpp

## Phase 3: User Story 1 - Hand the rest of the song to offline work from the notice (P1)

- [X] T003 [US1] Write tests/core_standalone/notice_handoff_offline_check.cpp: guided session with a three-task graph (harmony whole song -> motif -> bass, one role each), all handed to a test provider profile (consent, budget), task 1 Succeeded, task 2 Failed; offlineFallbackOffers lists task 2 with its session; handoffScopeForOffer -> previewHandoff(Offline) marks 2 and 3 switch, 1 keep_done, no consent; applyHandoff(user) moves exactly {id2, id3}; a scripted runner starts each unfinished task on its route (offline scripted, provider counted) until all succeed; finished role 0 starts, provider 0 starts, request census unchanged, 3/3 succeeded; planted: running before the handoff counts provider starts (shows the runner would dispatch to the provider)
- [X] T004 [US1] Add `openOfflineHandoff(song, sessions, session, parent)` (dialog deleted on close; session, every role, Offline selected, preview refreshed) in src/gui/provider_handoff_dialog.h/.cpp
- [X] T005 [US1] Add the "Han&d off..." (Alt+D; Alt+H is the Help menu) action, `setHandoffOpener`, `hasHandoffOpener`, `handoffButton`, `openHandoff` with the contract's status texts, enabled rule, accessible name/description and tab order after Continue offline in src/gui/offline_fallback_panel.h/.cpp
- [X] T006 [US1] Wire the opener in src/gui/studio_shell.cpp (provider->services(); null -> false; openOfflineHandoff)

## Phase 4: User Story 2 - An unreachable handoff is caught (P1)

- [X] T007 [US2] Extend tests/gui/test_offline_fallback_panel.cpp: failed provider task in a SQLite project -> select -> Hand off opens ProviderHandoffDialog (offline first, every role), handOff moves the task; planted panel without opener: action disabled, openHandoff false, status "The handoff is not available here; nothing was changed."; offer without session disabled
- [X] T008 [US2] Assert in tests/gui/test_composer_journey.cpp that the studio's offline fallback panel has a handoff opener

## Phase 5: Polish

- [X] T009 Build; run quickstart regex (QT_QPA_PLATFORM=offscreen)

## Dependencies

T001, T002 -> T003; T004 -> T005 -> T006 -> T007, T008 -> T009. MVP = US1.

## Parallel opportunities

T003 (core) and T004/T005 (gui) touch different files.
