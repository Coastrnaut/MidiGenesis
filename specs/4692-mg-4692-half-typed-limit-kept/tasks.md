---
description: "Task list for MG-4692: a half-typed session limit is never stored as no limit"
---

# Tasks: A half-typed session limit is never stored as "no limit"

**Input**: `specs/4692-mg-4692-half-typed-limit-kept/` (spec.md, plan.md, research.md, data-model.md,
contracts/limit-field.md, quickstart.md)

**Tests**: required. Each FR's case comes first and must fail before its change. Each FR has a plant (plan.md "Planted
faults"), kept outside the repository (`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4692/P<n>.patch`), applied, run red and
reverted; never committed.

**Rules for every task**: window code only (mg_core untouched); no request sent from a refused state; N1 exactly as spec.md
"Owner texts" (owner wording); no new settings key; Qt tests offscreen; builds and tests through the build/test token.

## Phase 1: Setup

- [X] T001 Create `tests/gui/test_mg4692_half_typed_limit.cpp` from the helpers of `tests/gui/test_mg4396_typed_limits.cpp` (studio window offscreen, mock adapter behind the real provider chain, temporary settings, `type()` and `focus()` key helpers, stored-settings reader, request counter) with empty cases `halfTypedNeverStored`, `onlyPlainZeroIsNoLimit`, `buttonRefusedWhileUnfinished`, `refusalIsNamed`, `everyNoLimitFieldRefuses`; register `backlog.mg_4692.<case>` in `tests/qt/CMakeLists.txt` beside `backlog.mg_4396.*` with RESOURCE_LOCK qt-offscreen

## Phase 2: Foundational (the finished-number rule; blocks every story)

- [X] T002 Add the pure check `finishedLimit(text, decimals, max, decimalPoint)` to `src/gui/typed_limit.h` with the rules of data-model.md "Finished number" verbatim: "spaces around the text are ignored"; "digits only for requests and tokens"; "cost: digits, optionally the field's decimal point and 1..decimals digits"; "value within the field's range"; "a zero value only as exactly \"0\""; a leading decimal point is refused; the point is the field's locale point
- [X] T003 Add `storeWhenTypedNoLimit(box, note)` to `src/gui/typed_limit.h`: calls `storeWhenTyped(box)` first (MG-4396 unchanged), then makes any unfinished text not acceptable to the box so it never becomes a value, and on the end of typing with an unfinished text puts the stored value back in the field, keeps the keyboard focus there and reports the refusal to `note`

## Phase 3: User Story 1 - A half-typed cost limit never turns into "no limit" (P1)

**Goal**: "0." in Max cost never changes the stored limit and blocks the Provider studio buttons. **Independent test**: `halfTypedNeverStored`, `buttonRefusedWhileUnfinished`, `onlyPlainZeroIsNoLimit` on Max cost.

- [X] T004 [US1] Write `halfTypedNeverStored`: for Max cost and each unfinished text of the spec ("", "-", "+", ".", ",", "0.", "0,", "1e", "1e3", "0x1", "  ", "12a", a number above the range, plus "0.0", "00", ".0", "0.25001", ".5"), end the typing by Enter, Tab and a click on another field; the stored cost limit stays as before and the field shows it; also close the Provider studio page with "0." still typed and reopen it: nothing was stored and no question was asked; red today for "0." and the zero texts
- [X] T005 [US1] Write `onlyPlainZeroIsNoLimit`: exactly "0" stores 0; "0.0", "00", ".0" store nothing; red today
- [X] T006 [US1] Use `storeWhenTypedNoLimit` for `maxCost_` in `src/gui/provider_studio.cpp:255-259` (replacing `storeWhenTyped(maxCost_)`); T004 and T005 green for Max cost
- [X] T007 (log: backlog.mg_4692.button_refused_while_unfinished green with the mended test in gate 11, MG-1807 run 20261228T052659Z at 6ce317f03b; named by `closeout/boxes-gate12.md`) [US1] Write `buttonRefusedWhileUnfinished`: "0." in Max cost with a stored limit of 5 and with a stored limit of 0; each of "Use these limits", "Check status", batch offer, send and collect sends nothing (mock adapter count 0), confirms nothing (a lost limit stays in `studio/unconfirmed`), keeps the stored value and shows a refusal note for the field (its exact N1 text is checked in T011); also a button press after the field was left by a mouse click (focus out by mouse, then the click) is refused; two unfinished fields at one press give one N1 line each (analyze C1); red today
- [X] T008 [US1] Make `ProviderStudio::takeTypedLimits` (`src/gui/provider_studio.cpp:1113-1115`, declared `src/gui/provider_studio.h:95`) return false when any of the three fields holds an unfinished text (after showing N1); make `confirmLimits` (`:1117-`), `checkStatus` (`:1212-`) and the batch button handler (`:359-366`) stop at once on false; T007 green

## Phase 4: User Story 2 - Every "0 = no limit" field follows the same rule (P1)

**Goal**: Max requests, Max tokens and the provider panel's Requests/session behave like Max cost. **Independent test**: `everyNoLimitFieldRefuses`.

- [X] T009 [US2] Write `everyNoLimitFieldRefuses`: the T004 texts and the four ways to end typing on `studioMaxRequests`, `studioMaxTokens`, `studioMaxCost`, `providerMaxRequests`; stored settings unchanged; exactly "0" stores 0 in each; a step (Up arrow) while "0." is typed steps from the stored value, never from the typed text (analyze C2); red today for the integer fields with "0." and "00"
- [X] T010 [US2] Use `storeWhenTypedNoLimit` for `maxRequests_` and `maxTokens_` in `src/gui/provider_studio.cpp:258` and for `maxRequests_` only in `src/gui/panels.cpp:694-695` (leave `providerMaxTokens` and `providerTimeout` on `storeWhenTyped`: their minimum is 1); T009 green

## Phase 5: User Story 3 - The person learns what to do (P2)

**Goal**: N1 names the field, the typed text, the value in force and "Type 0 for no limit"; it is read by screen readers. **Independent test**: `refusalIsNamed`.

- [X] T011 [US3] Write `refusalIsNamed`: "-" then Tab in Max cost shows N1 with the field's label and the stored value ("no limit" for 0) as the note text and its accessible description, focus stays in the field; typing "0.25" and Enter clears N1 and stores 0.25; red today
- [X] T012 [US3] Show N1 (text exactly "Not taken: \"%1\" is not a finished number for %2. The limit stays %3. Type 0 for no limit.", owner wording in a code comment) in the Provider studio limits note and in a note line under the provider panel's limit row (`src/gui/panels.cpp`), set as accessible description; clear it when a finished number is stored in that field; T011 green

## Phase 6: Polish and cross-cutting

- [ ] T013 Apply plants P1-P7 (plan.md) one at a time and keep each red log and the green log in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4692/`
- [x] T014 (outside reader's report `closeout/boxes-gate12.md`, read at 6ce317f03b: all seven backlog.mg_4396.*, test_mg4396_typed_limits, test_mg4318_settings_keep_newer, test_provider_studio and the studio suite green in gate 11, MG-1807 run 20261228T052659Z) Run `backlog.mg_4396.*`, `test_mg4318_settings_keep_newer` and `test_provider_studio` (regression) plus the studio suite of cycle-time rule 2; all green (note: agent-ninja-product skipped per lead, 12-25; the joiner's check and gate 7 cover it; box stays open until the gate log exists) Partial 12-25: backlog.mg_4396.* green in test-features-6.log; test_mg4318_settings_keep_newer and test_provider_studio green in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4710/test-quick-1.log; the studio suite is not yet run, so the box stays open.
- [X] T015 Run one case with a comma decimal language (`QLocale::setDefault` to a comma locale in `test_mg4692_half_typed_limit.cpp`): "0," is refused like "0."; green

- [X] T016 [US2] Write `ownDisplayIsNotTyped` (outside judge gap, Review answer 1): with 0 stored, Max cost shows "0.0000"; Tab, Enter and a click elsewhere on that untouched text, and on "0.0000" typed over itself, and on "5.0000" with 5 stored, store nothing, show no N1 and are not refused again at the next Tab; a Provider studio button press with the field's own display goes ahead (the mock adapter counts the request); register `backlog.mg_4692.own_display_is_not_typed`
- [X] T017 [US2] Write `panelButtonClick` (outside judge gap, Review answer 2): "0." in the provider panel's Requests/session; a click on a panel button that takes the focus (focus out by mouse) refuses the text with N1 in the panel note and the stored `providers/limits/maxRequestsPerSession` unchanged; a click that does not take the focus (programmatic click) leaves the text in the field unfinished and stores nothing; register `backlog.mg_4692.panel_button_click`
- [X] T018 [US3] Write `refusedTextLeavesNoTrace` (outside judge gap, FR-004, CHK017): for "-", "0." and "12a" refused in each of the four fields, every stored settings key and value is byte-for-byte as before and no stored value contains the refused text; the refused text appears only in N1 on the page; register `backlog.mg_4692.refused_text_leaves_no_trace`

## Dependencies

Phase 1 -> Phase 2 -> US1 (T004-T008) -> US2 (T009-T010) -> US3 (T011-T012) -> Polish. US2 needs T003; US3 needs T003 and T008.

## Parallel examples

- T004 and T005 (different cases in the same new file, written by one hand in sequence; no source conflict).
- T009 can be written while T008 is built (test file only).

## Implementation strategy

MVP is US1 on Max cost (T004-T008): it closes the reported "0." case and the button path. Then the other three fields (US2),
then N1 and its accessibility (US3). Each case is written red first, then made green, then its plant is applied once.

Ticks (2026-12-25) from MidiGenesis-tmp/spec-handover/mg-4710/test-features-3.log: backlog.mg_4692 half_typed_never_stored,
only_plain_zero_is_no_limit, refusal_is_named, own_display_is_not_typed, panel_button_click, refused_text_leaves_no_trace,
comma_language and backlog.mg_4396.*, test_mg4318_settings_keep_newer passed. Open: T007/T008 and T009 (test fixes 29244f7179
and 6155d711f2, rerun pending), T013 plants, T014.

Ticks (2026-12-25, after the integ/rolling merge 0e845699b6) from MidiGenesis-tmp/spec-handover/mg-4710/test-features-6.log: all
backlog.mg_4692.* and backlog.mg_4396.* passed. Open: T013 (GUI plants not run: token time), T014 (test_provider_studio not run).
