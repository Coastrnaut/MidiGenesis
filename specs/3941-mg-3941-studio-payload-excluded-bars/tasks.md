# Tasks: Payload inspector lists the bars left out of the request

**Input**: Design documents from `specs/3941-mg-3941-studio-payload-excluded-bars/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/excluded-bars-section.md

**Tests**: requested (spec SC-001..SC-006); one offscreen test file `tests/gui/test_payload_inspector_excluded.cpp`.
**Build**: per the lead's ruling the build and test run once for MG-3940..3946 together (T012).

## Phase 1: Setup

- [x] T001 Add `ExcludedBarsInput` (`Result<mg::ai::ExcludedBarListing> listing`, `mg::Json context`, `int songBars`), `ExcludedBarsSource` (`std::function<ExcludedBarsInput(bool shareTitle, bool shareTrackNames)>`, no I/O), `setExcludedBarsSource`, `excludedBarsShown()`, `excludedBarRows()`, `excludedBarsText()` to src/gui/payload_inspector.h (contract §Interface)

## Phase 2: Foundational

- [x] T002 Add the section widgets to src/gui/payload_inspector.cpp: title label `payloadExcludedTitle` "Bars left out of this request", list `payloadExcludedBars` (accessible name "Bars left out of this request", tab-reachable), text label `payloadExcludedText`; all hidden while no source is set (FR-008, FR-011), placed below the payload text and above the buttons (FR-012)

## Phase 3: User Story 1 - See which bars stay on this computer (P1) MVP

**Independent test**: planted 12-bar song, scopes: selection bars 5-8; a private track; private regions; rows and text equal the core.

- [x] T003 [US1] Write the row wording in src/gui/payload_inspector.cpp: "bar N" when first == last else "bars N-M"; outside_selection "<bars>: outside the selection", private_track "<track>, <bars>: private track", private_region "<track>, <bars>: private region" (FR-002)
- [x] T004 [US1] In `rerender()` of src/gui/payload_inspector.cpp call the source with the current sharing choices, run `mg::ai::checkExcludedBars(listing, context, songBars)`, and on success fill the list in the core order and set the text label to the core `listing.text` unchanged; the list's accessible description is the section text (FR-001, FR-003, FR-005, FR-011)
- [x] T005 [P] [US1] Test slot `rowsMatchTheCore` in tests/gui/test_payload_inspector_excluded.cpp: three planted scopes, rows equal the core rows one for one (count, order, reason, track, bars) rendered with the contract wording, text equal to the core text; the payload text `previewText()` is the same with and without the source; the list's accessible name is "Bars left out of this request" (SC-001, FR-011, FR-012)
- [x] T006 [P] [US1] Test slot `sharingToggleReReads` in tests/gui/test_payload_inspector_excluded.cpp: toggling "Share track names" calls the source again with the new choice (FR-005)

## Phase 4: User Story 2 - Told plainly when nothing is left out (P1)

- [x] T007 [US2] In src/gui/payload_inspector.cpp, with zero rows show "No bars are left out of this request. " followed by the core text and an empty list (FR-004)
- [x] T008 [P] [US2] Test slot `nothingLeftOut` in tests/gui/test_payload_inspector_excluded.cpp: whole-song scope, no private parts: zero rows and the exact text "No bars are left out of this request. The notes of every bar of the selected tracks in bars 1-12 are sent." (SC-002)

## Phase 5: User Story 3 - A list that does not match is never shown as true (P2)

- [x] T009 [US3] In src/gui/payload_inspector.cpp: a listing error shows "The bars left out could not be listed: <message>"; a failed check shows "The list of bars left out does not match this request (<code>): nothing can be sent from this preview."; in both, no rows, Send disabled and its tooltip set to the section text; otherwise Send follows the existing rule and its tooltip is cleared (FR-006, FR-007)
- [x] T010 [P] [US3] Test slot `mismatchAndFailureDisableSend` in tests/gui/test_payload_inspector_excluded.cpp: a planted listing naming a sent bar as private (excluded.sent_bar), a listing with a null context, and an empty-selection listing error: each shows its message, no rows, Send disabled; `chooseSend()` leaves `sendChosen()` false (SC-003)

## Phase 6: Polish

- [x] T011 [P] Test slots `withoutSourceUnchanged` (no section shown, Send as before) and `fortyRows` (40 private regions: 40 rows, section ready in under 100 ms) in tests/gui/test_payload_inspector_excluded.cpp; no server or socket is created in the file, the payload body is byte-identical with and without the source, and no row or text holds the song's track name "Lead Synth" (track names not shared) (SC-004, SC-005, SC-006, FR-009, FR-010)
- [X] T012 Combined build of MG-3940..3946 (targets test_payload_inspector_excluded, test_payload_inspector_dialog) and offscreen run through the test token: `ctest -R "^(test_payload_inspector_excluded|test_payload_inspector_dialog)$"`; both pass (quickstart.md) (2026-12-24, slot-2b at e184ec5595: both passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log; planted-3941-no-check turns mismatchAndFailureDisableSend red, spec-handover/3941-plants-run-2026-12-24/test-plantA.log)

## Dependencies

T001 → T002 → T003/T004 → T007 → T009; test slots T005, T006, T008, T010, T011 can be written in parallel once T001 is
fixed (one file, written in one pass); T012 last.

## Implementation Strategy

MVP is US1 (T001-T006). US2 and US3 are small additions in the same render function. All code is written first and
built once with the other studio parts (T012).

## Phase 7: Convergence

- [ ] T013 Reach the section from a studio window action: no product route gives the inspector a listing (`setExcludedBarsSource` has no caller in src/; ProviderStudio::inspectPayload, the only product inspector, carries no bar-scoped context), so FR-001..FR-012 are met only in tests; a window route with a bar-scoped request is owned by MG-4550 (built but never reached; the lead, 2026-12-23), not built here, per FR-001, US1/AC1 (missing)

## Gate 4c review (2026-12-25)

- T013 open: setExcludedBarsSource has no caller in src/; no studio window route reaches the section (owned by MG-4550).
