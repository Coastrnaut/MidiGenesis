# Tasks: The privacy notice shows when it is out of date and can be read again

**Input**: Design documents from `specs/3942-mg-3942-studio-notice-refresh/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/notice-refresh.md

**Tests**: requested (SC-001..SC-006); one offscreen test file `tests/gui/test_ai_settings_notice_refresh.cpp`.
**Build**: once for MG-3940..3946 together (T011).

## Phase 1: Setup

- [x] T001 Declare in src/gui/ai_settings_page.h: `QStringList checkNotice()`, `QString noticeMark() const`, `static QString noticeLineName(const std::string& id)`, members `mg::ai::PrivacySummary shown_`, `QStringList announced_`, `QLabel* noticeMark_`, `QPushButton* refreshNotice_`, `QTimer* noticeTimer_`, and a `hideEvent` override (contract §Public methods)

## Phase 2: Foundational

- [x] T002 In src/gui/ai_settings_page.cpp add the mark label `aiPrivacyStale` (accessible name "Notice status", hidden) and the button `aiPrivacyRefresh` "Refresh notice" (always shown and enabled, after the notice in tab order, clicked → `refreshPrivacy()`) inside the "What is sent and to whom" group; make `refreshPrivacy()` store the summary in `shown_`, hide and clear the mark and clear `announced_` (FR-005, FR-006, FR-009)

## Phase 3: User Story 1 - See that the notice no longer matches (P1) MVP

- [x] T003 [US1] Implement `checkNotice()` in src/gui/ai_settings_page.cpp: `noticeStaleIds(shown_, qt::privacyInputFor(settings_, currentPolicy))`; empty → mark hidden and cleared, `announced_` cleared; else the mark "Out of date: 1 line of this notice no longer matches the current settings (<names>). Choose Refresh notice to read it again." or "Out of date: N lines of this notice no longer match the current settings (<names>). ..." with names joined by ", " in the core's order; the notice text is not touched (FR-001, FR-002, FR-004)
- [x] T004 [US1] Implement `noticeLineName` in src/gui/ai_settings_page.cpp: recipient_header "who receives it", retention_facts "retention facts", title "song title", track_names "track names", score_context "song summary", else the id with "_" as " " (FR-003)
- [x] T005 [US1] Post the alert in `checkNotice()` (src/gui/ai_settings_page.cpp) through `deps_.post(text, false)` only when the changed set is non-empty and differs from `announced_`: "The privacy notice in AI settings is out of date; choose Refresh notice to read it again." (FR-007)
- [x] T006 [US1] Run `checkNotice()` in `showEvent` and start `noticeTimer_` (2000 ms, calls `checkNotice()`); stop it in `hideEvent` (src/gui/ai_settings_page.cpp) (FR-001)
- [x] T007 [P] [US1] Test slots `currentHasNoMark` and `changesAreMarked` in tests/gui/test_ai_settings_notice_refresh.cpp: no change → empty mark; title shared, track names shared, context size limit changed → the mark names exactly `noticeStaleIds` translated by `noticeLineName`, with the 1-line and N-line wordings; the notice text is unchanged; a change undone clears the mark at the next check; saving the local connection (the page's own change) leaves no mark; the mark is named "Notice status" and the Refresh notice button takes tab focus (SC-001, FR-006, FR-009)

## Phase 4: User Story 2 - Read the notice again (P1)

- [x] T008 [P] [US2] Test slot `refreshClearsTheMark` in tests/gui/test_ai_settings_notice_refresh.cpp: after each planted change, Refresh notice (the button's click) shows `privacySummaryText(describeWhatIsSent(privacyInputFor(settings, policy)))` and an empty mark; refreshing a current notice changes nothing (SC-002)

## Phase 5: User Story 3 - Checking and refreshing never contact anything (P1)

- [x] T009 [P] [US3] Test slot `nothingIsContacted` in tests/gui/test_ai_settings_notice_refresh.cpp: detection on open off, counting detection runner and key tester; 50 checks and 50 refreshes leave both counts at 0; no server is created; one check under 10 ms (SC-003, SC-006, FR-008, FR-010)

## Phase 6: Polish

- [x] T010 [P] Test slot `alertOncePerState` in tests/gui/test_ai_settings_notice_refresh.cpp: 10 checks on the same out-of-date state post one alert; a new changed line posts again; after Refresh notice the next out-of-date state posts again; the timer is running only while the page is shown (SC-004, FR-001)
- [X] T011 Combined build of MG-3940..3946 (targets test_ai_settings_notice_refresh, test_ai_settings_page) and offscreen run through the test token; both pass (SC-005, quickstart.md) (2026-12-24, slot-2b at e184ec5595: both passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log)
- [X] T012 (run 2026-12-24, slot-2b at e184ec5595: passes, group-logs/g3/test-green-1.log; planted-3942-offline-marked turns offlineHasNothingToMark red, spec-handover/3942-plants-run-2026-12-24/test-plantA.log) Test slot `offlineHasNothingToMark` in tests/gui/test_ai_settings_notice_refresh.cpp: with the offline default a changed sharing choice gives no mark and no alert; a server chosen elsewhere marks the notice; planted: the same changes with a server are marked, 3 of 3 (written; one-file checks only, not run)

## Dependencies

T001 → T002 → T003-T006; test slots T007-T010 are one file written in one pass; T011 last.

## Implementation Strategy

MVP is US1 (T001-T007); US2 reuses `refreshPrivacy()`; US3 is a property of the design, proven by T009. All code is
written first and built once with the other studio parts.
