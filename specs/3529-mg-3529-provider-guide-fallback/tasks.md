# Tasks: Provider guide says that no switch is silent (MG-3529)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)
**Tests**: no new test; the existing docs checks verify the guide (quickstart.md).

## Phase 1: User Story 1 - a reader checks that no switch is silent (P1)

- [x] T001 [US1] In `docs/guides/ai-composer.md`, paragraph "What is the same for all of them" (provider table), state
  that no provider change happens by itself, remote or local, that only the person switches with the new provider's
  consent, and that the offline fallback is always announced with its reason; point to the Source facts rows (FR-001,
  FR-002).
- [x] T002 [US1] In the same guide's Source facts table add the row for the refused automatic switch
  (`include/midigenesis/ai/online_offer.h`, `requestSwitch`, `tests/core_standalone/online_offer_check.cpp::switches`,
  `offer.switch_refused`) (FR-003).
- [x] T003 [US1] Add the row for the announced fallback (`include/midigenesis/ai/online_offer.h`,
  `fallback(FallbackReason r)`, `tests/core_standalone/online_offer_check.cpp::fallbackAnnounced`, `-`) (FR-004).
- [x] T004 [US1] Search `docs/guides/*.md` for any sentence describing an automatic provider change (to a local model or
  another provider); fix any found (FR-005, SC-003).

## Phase 2: Polish

- [x] T005 Build Release and run the quickstart checks through the test token; record the result in quickstart.md
  (SC-002, SC-004).
- [x] T006 Confirm the docs count is unchanged and no file outside `docs/guides/ai-composer.md` and this spec folder
  changed (FR-006).

## Dependencies

T001-T004 are independent edits of one file (do them in order); T005-T006 follow them.
