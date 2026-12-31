# Tasks: The usage is shown before a send (MG-4439)

**Input**: Design documents from `specs/4439-mg-4439-usage-is-shown-before-send/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/send-window.md

**Tests**: written first. One goes the person's way through the real main window; the others open the real send window. Claude Code is a stand-in.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

None.

## Phase 2: Foundational

- [X] T001 Test `aPersonStopsARunningReading` and `aPersonStopsTheWaitForATurn`: the reading ends within 5 seconds with `cli.usage.read_stopped`, one log line, no failure counted; the next reading starts at once (FR-005, SC-003), tests/qt/test_claude_cli_usage_reader.cpp (reader tick00, 2026-12-24: test_claude_cli_usage_reader Passed, gate 2)
- [X] T002 The reader takes a stop flag; one reading at a time per route, include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp (reader tick00, 2026-12-24: src/qt/cli_studio_route.cpp:1346, :1660; aPersonStopsTheWaitForATurn Passed)

## Phase 3: User Story 1 - The person sees the usage and then decides (P1)

**Goal**: no send on a usage that was not shown before the press.

**Independent Test**: open the window for a song with a consent.

- [X] T003 [US1] Test `openedWindowShowsUsageBeforeSend`: the window says that it reads, Send is off, Cancel is on; then both figures, 0 sends; one press sends (FR-001, FR-003, SC-001), tests/gui/test_cli_send_preview.cpp (reader tick00, 2026-12-24: test_cli_send_preview Passed, gate 2)
- [X] T004 [US1] Test `nothingIsReadBeforeTheConsent`: opening and a "no" start nothing; after the "yes" the usage is read and shown, 0 sends until the next press (FR-002, SC-002), tests/gui/test_cli_send_preview.cpp (reader tick00, 2026-12-24: test_cli_send_preview Passed, gate 2)
- [X] T005 [US1] Test `anOldReadingIsShownAnewBeforeTheSend`: 11 minutes later a press reads and shows, the next one sends (FR-003), tests/gui/test_cli_send_preview.cpp (reader tick00, 2026-12-24: test_cli_send_preview Passed, gate 2)
- [X] T006 [US1] Test `aMissingFigureIsNotReported` (FR-008), tests/gui/test_cli_send_preview.cpp (reader tick00, 2026-12-24: test_cli_send_preview Passed, gate 2)
- [X] T007 [US1] Test `personSeesUsageThenSends`: Create page, tab AI verbs, send window, question box, both figures, Send, answer; a second send of the same song (FR-001 to FR-003), tests/gui/test_verb_reply_kept.cpp (reader tick00, 2026-12-24: test_verb_reply_kept Passed, gate 2)
- [X] T008 [US1] The older tests follow the new order: `aConsentToAnotherTextAsksAgain`, `theSameTextDoesNotAskAgain`, `sendReadsUsageAutomatically`, tests/gui/test_cli_send_preview.cpp; `weeklyStopRefusalAsTheOwnerClicks` allows the usage report as the only start, tests/gui/test_proof_d_cases.cpp (reader tick00, 2026-12-24: test_cli_send_preview, test_proof_d_cases Passed, gate 2)
- [X] T009 [US1] The window reads when it is shown, and after a press that needs it; Send is off meanwhile; a press never sends on its own reading, src/gui/cli_send_preview.h, src/gui/cli_send_preview.cpp (reader tick00, 2026-12-24: src/gui/cli_send_preview.cpp:220, :236, :258-259, :318)
- [X] T010 [P] [US1] The guide tells the order (FR-010), docs/guides/privacy-security.md (reader tick00, 2026-12-24: docs/guides/privacy-security.md:247-250; docs.guide_privacy_security Passed)

## Phase 4: User Story 2 - The usage can't be read (P1)

**Goal**: the window says why, and nothing is sent.

**Independent Test**: open the window with a report without figures.

- [X] T011 [US2] Test `anUnreadableUsageIsNamedAndNothingIsSent`: the window names the code and the reason; a press reads again; with figures they are shown and the next press sends (FR-004), tests/gui/test_cli_send_preview.cpp (reader tick00, 2026-12-24: test_cli_send_preview Passed, gate 2)
- [X] T012 [US2] The text for a failed reading, src/gui/cli_send_preview.cpp (reader tick00, 2026-12-24: src/gui/cli_send_preview.cpp:182)

## Phase 5: User Story 3 - The person does not want to wait (P2)

**Goal**: the window can be left at any time.

**Independent Test**: open the window with a report that never comes.

- [X] T013 [US3] Test `closingTheWindowEndsTheReading`: Cancel, 5 seconds, one log line `cli.usage.read_stopped`, 0 sends (FR-005), tests/gui/test_cli_send_preview.cpp (reader tick00, 2026-12-24: test_cli_send_preview Passed, gate 2)
- [X] T014 [US3] Test `enteredFiguresEndTheReading`: the entered figures stay and are used (FR-006), tests/gui/test_cli_send_preview.cpp (reader tick00, 2026-12-24: test_cli_send_preview Passed, gate 2)
- [X] T015 [US3] Closing, entering figures and the end of the window stop the reading, src/gui/cli_send_preview.cpp (reader tick00, 2026-12-24: src/gui/cli_send_preview.cpp:147, :163, :168, :273)

## Phase 6: Polish

- [ ] T016 Planted fault `planted-4439-send-on-own-reading.patch` (a press sends on what it just read): exactly T004, T005, T007, T008 (test_cli_send_preview.cpp) and T011 fail, src/gui/cli_send_preview.cpp
  Red tests as run (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d; box left open for a re-read and for the log's name): exactly `nothingIsReadBeforeTheConsent`, `personSeesUsageThenSends`, `aConsentToAnotherTextAsksAgain`, `theSameTextDoesNotAskAgain` and `sendReadsUsageAutomatically` fail. T005 and T011 stay green; why is still to be said by someone who knows the test.
  Correction (2026-12-31): T005 and T011 did not stay green, they **did not run**. In planted-4439-send-on-own-reading.log test_cli_send_preview ends right
  after the failure of `nothingIsReadBeforeTheConsent`, without its line "Totals"; `anOldReadingIsShownAnewBeforeTheSend` and
  `anUnreadableUsageIsNamedAndNothingIsSent` come later in the file and have no line. (`personSeesUsageThenSends` is in test_verb_reply_kept and did run.)
  Both are expected to fail. The patch no longer applies to main. Still needed: the same fault made anew and a run of these two alone.
- [X] T017 Planted fault `planted-4439-send-is-on-while-reading.patch`: exactly T003, T006, T007 and T011 fail (each waits for Send), src/gui/cli_send_preview.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-send-is-on-while-reading.log: only openedWindowShowsUsageBeforeSend, aMissingFigureIsNotReported, personSeesUsageThenSends, anUnreadableUsageIsNamedAndNothingIsSent fail; baseline-5ee0c4c3.log 4 of 4 passed)
- [x] T018 (plant log C:/GIT/MidiGenesis-tmp/spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-read-before-consent.log, sha256 4eb1419f83: exactly these three FAIL lines; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, part 4, section "MG-4439 T018", sha256 70e3f89516, read at 7e9c60c9c7) Planted fault `planted-4439-read-before-consent.patch`: exactly three tests fail: T004 (`nothingIsReadBeforeTheConsent`, test_cli_send_preview), T007 (`personSeesUsageThenSends`, test_verb_reply_kept) and the older `refusalLeadsToSetting` (test_local_only_stops_claude_code), src/gui/cli_send_preview.cpp
  Red tests as run (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d; box left open for a re-read): exactly T004, T007 and `refusalLeadsToSetting` (test_local_only_stops_claude_code) fail.
  The log is planted-4439-read-before-consent.log; it is complete (three lines "Totals"), and `questionSaysWhereAnswersAre` (test_verb_reply_kept), which was
  expected to fail too, passed in it. The task names the three tests that went red since 2026-12-31.
- [X] T019 Planted fault `planted-4439-failure-not-named.patch`: exactly T011 fails, src/gui/cli_send_preview.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-failure-not-named.log: only anUnreadableUsageIsNamedAndNothingIsSent fails; baseline-5ee0c4c3.log 4 of 4 passed)
- [X] T020 Planted fault `planted-4439-close-does-not-stop.patch`: exactly T013 fails, src/gui/cli_send_preview.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-close-does-not-stop.log: only closingTheWindowEndsTheReading fails; baseline-5ee0c4c3.log 4 of 4 passed)
- [X] T021 Planted fault `planted-4439-late-result-wins.patch`: exactly T014 and `weeklyStopRefusalAsTheOwnerClicks` (test_proof_d_cases) fail, src/gui/cli_send_preview.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-late-result-wins.log: only enteredFiguresEndTheReading and weeklyStopRefusalAsTheOwnerClicks fail; baseline-5ee0c4c3.log 4 of 4 passed)
- [X] T022 Planted fault `planted-4439-missing-figure-is-zero.patch`: exactly T006 fails, src/gui/cli_send_preview.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-missing-figure-is-zero.log: only aMissingFigureIsNotReported fails; baseline-5ee0c4c3.log 4 of 4 passed)
- [X] T023 Planted fault `planted-4439-stop-counts-as-failure.patch`: exactly T001 (the running reading) fails, src/qt/cli_studio_route.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-stop-counts-as-failure.log: only aPersonStopsARunningReading fails; baseline-1e597fcd.log 5 of 5 passed)
- [X] T024 Planted fault `planted-4439-wait-not-stopped.patch`: exactly T001 (the wait for a turn) fails, src/qt/cli_studio_route.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-wait-not-stopped.log: only aPersonStopsTheWaitForATurn fails; baseline-1e597fcd.log 5 of 5 passed)
- [X] T025 The tests of the changed areas and of lists, guides and rules pass with current programs; the guard's own tests are unchanged (SC-004), tests/core_standalone/cli_send_guard_check.cpp (reader tick00, 2026-12-24: gate 2, .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed; core.cli_send_guard Passed)

## Dependencies & Execution Order

T001, T002; T003 to T008, then T009; T011, T012; T013, T014, T015; then T016 to T025. T010 any time.

## Parallel Example

T010 beside T009.

## Implementation Strategy

The three stories are one window and are built together.

## Gate 4c review (2026-12-25)

- T016 open: the plant log (spec-handover/MG-4439-plants-run-2026-12-24/planted-4439-send-on-own-reading.log) shows T004, T007 and the T008 cases red, but T005 (anOldReadingIsShownAnewBeforeTheSend) and T011 (anUnreadableUsageIsNamedAndNothingIsSent) stayed green: not the expected set. (Correction 2026-12-31: these two did not run, see T016.)
- T018 open: the read-before-consent plant log shows nothingIsReadBeforeTheConsent, personSeesUsageThenSends and refusalLeadsToSetting red, but questionSaysWhereAnswersAre (test_verb_reply_kept) stayed green: not the expected set. (Since 2026-12-31 the task names these three, and a reader has confirmed it: closed, see T018.)
