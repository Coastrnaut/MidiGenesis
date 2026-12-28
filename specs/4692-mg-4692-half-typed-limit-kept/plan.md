# Implementation Plan: A half-typed session limit is never stored as "no limit"

**Branch**: `spec/high-4692-4695` (MG-4692) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4692-mg-4692-half-typed-limit-kept/spec.md`.

## Summary

The four "0 = no limit" fields accept only a finished number. A text that is not one (for example "0.", "", "-") is never
turned into a value: the field keeps and shows the stored value, the page shows N1 (owner wording), and a Provider studio
button whose action would use the limits does not go ahead. Only the plain text "0" means no limit. Finished numbers keep the
MG-4396 and MG-4318 behaviour.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: Qt 6 Widgets (`src/gui`): `QSpinBox`, `QDoubleSpinBox`

**Storage**: the studio settings (`qt::StudioProviderPrefs`, provider settings); no new key

**Testing**: CTest, offscreen. New `tests/gui/test_mg4692_half_typed_limit.cpp`, registered in `tests/qt/CMakeLists.txt` as
`backlog.mg_4692.<case>` beside `backlog.mg_4396.*` (same `qt-offscreen` resource lock). Regression:
`tests/gui/test_mg4396_typed_limits.cpp`, `tests/gui/test_mg4318_settings_keep_newer.cpp`, `tests/gui/test_provider_studio.cpp`.

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio

**Performance Goals**: none (one text check when typing ends)

**Constraints**: mg_core untouched (window code only); no request sent from a refused state; existing typed-limit tests stay
green; no new settings key

**Scale/Scope**: 4 source files (`typed_limit.h`, `provider_studio.cpp/.h`, `panels.cpp`), 1 new test file

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only | pass |
| II Local-first core | core not touched | pass |
| III Safe optional integrations | a refused limit never opens an unlimited paid send (budget and cost limits respected) | pass |
| V Proportionate verification | one plant per FR, each turning a named test red | pass |
| VI Honest quality | the page never shows a limit that is not in force; N1 names the refusal | pass |
| VII Privacy | nothing typed is stored or logged (spec FR-004) | pass |
| Studio 2.0 | "reserve budget durably", "no unauthorized spending" hold | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001, FR-002 (finished number)**: a pure check `finishedLimit(text, decimals, max, decimalPoint)` in
  `src/gui/typed_limit.h` returns the number or nothing (rules in [data-model.md](data-model.md)). The four fields get a
  guard (`storeWhenTypedNoLimit`, an event filter) that checks the text when typing ends (Enter, focus out, the page hiding, a
  button's `takeTypedLimits`), never key by key, so "0.25" can still be typed; an unfinished text is put back to the stored
  value before the spin box would turn it into a value (analyze I1). A text equal to the field's own display of the
  stored value (`textFromValue(value())`, for example "0.0000") is left alone: no store, no N1.
- **FR-003 (buttons)**: `ProviderStudio::takeTypedLimits` (`provider_studio.cpp:1113-1115`) returns false when any of the three
  Provider studio fields holds an unfinished text; `confirmLimits` (`:1117`), `checkStatus` (`:1212`) and the batch buttons
  (`:359-366`) stop at once, send nothing and show N1.
- **FR-004 (notice)**: on the end of typing with an unfinished text, the field shows the stored value again, keeps the keyboard
  focus, and the page note shows N1 (also as accessible description). N1 is cleared when a finished number is stored there.
  The Provider studio uses its limits note; the provider panel (`panels.cpp:694-695`) a note line under its limit row.
- **FR-005**: the same wrapper on `studioMaxRequests`, `studioMaxTokens`, `studioMaxCost`, `providerMaxRequests`.
- **FR-006**: `storeWhenTyped` and `onTypedAgain` (`typed_again.h`) are unchanged; the wrapper calls `storeWhenTyped` first.
- **FR-007**: covered by FR-003 and the tests' request counter.

## Planted faults

| Plant | Change | Red test |
|---|---|---|
| P1 | accept an unfinished text as its number | `backlog.mg_4692.halfTypedNeverStored` |
| P2 | accept any zero text as no limit | `backlog.mg_4692.onlyPlainZeroIsNoLimit` |
| P3 | let the button act on the old value | `backlog.mg_4692.buttonRefusedWhileUnfinished` |
| P4 | refuse without N1 | `backlog.mg_4692.refusalIsNamed` |
| P5 | apply the rule to Max cost only | `backlog.mg_4692.everyNoLimitFieldRefuses` |
| P6 | store on every key press | `backlog.mg_4396.costTypedKeyByKey` |
| P7 | send after the refusal | `backlog.mg_4692.buttonRefusedWhileUnfinished` |

Evidence: each plant's red log and the green log in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4692/` (never committed); the
batch gate's test-product log is the record.

## Project Structure

```text
specs/4692-mg-4692-half-typed-limit-kept/  spec.md, plan.md, research.md, data-model.md, quickstart.md,
                                           contracts/limit-field.md, checklists/
src/gui/typed_limit.h, provider_studio.cpp, provider_studio.h, panels.cpp
tests/gui/test_mg4692_half_typed_limit.cpp (new); tests/qt/CMakeLists.txt
```

**Structure Decision**: existing layout; the rule sits next to the MG-4396 helper it extends.

## Complexity Tracking

None.
