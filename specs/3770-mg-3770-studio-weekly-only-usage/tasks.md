# Tasks: Studio weekly-only usage (MG-3770)

**Input**: Design documents from `specs/3770-mg-3770-studio-weekly-only-usage/`
**Tests**: requested by AC-1..AC-3.

## Phase 1: Foundational

- [ ] T001 Add `bool fiveHourReported = true` to writeUsage in include/midigenesis/ai/factory.h and src/ai/factory/factory_run.cpp: true writes the same fields as today; false writes `five_hour_percent` null and `five_hour_reported` false (the weekly figure still validated 0..100)

## Phase 2: User Story 1 - A weekly-only reading is kept as such (P1)

- [ ] T002 [US1] Pass the reading's fiveHourReported to writeUsage in src/gui/factory_ask_view.cpp
- [ ] T003 [US1] Add a weekly-only planted reading slot (3 songs done; usage.json five_hour_percent null, five_hour_reported false) and assert the session-figure case keeps five_hour_percent 5 with no five_hour_reported field, in tests/gui/test_factory_ask.cpp

## Phase 3: User Story 2 - The runner reads it right (P1)

- [ ] T004 [US2] In typedInReading (src/ai/factory/factory_run.cpp) read `five_hour_reported` false as fiveHourReported false with fiveHourPercent 0; otherwise unchanged (a null five-hour figure stays -1, invalid)
- [ ] T005 [US2] In tests/core_standalone/factory_run_check.cpp: a weekly-only usage.json (weekly 20) lets one send with usage_before five_hour_percent null and five_hour_reported false; weekly-only at 79 stops with cli.usage.weekly_stop; five_hour_percent null without the flag pauses with factory.usage_unknown; the file written with the flag true has no five_hour_reported field

## Phase 4: Polish

- [ ] T006 Build mg_core_tests and test_factory_ask through the build token; run `^core\.factory_run$` and `^test_factory_ask$` (QT_QPA_PLATFORM=offscreen)

## Dependencies

T001 before T002 and T004; tests after their code; T006 last. US1 and US2 touch different files except T001.
