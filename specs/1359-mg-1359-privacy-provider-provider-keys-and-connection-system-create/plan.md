# Implementation Plan: MG-1359 Free-text requests go to the local model first

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1359-mg-1359-privacy-provider-provider-keys-and-connection-system-create/spec.md`

## Summary

The behaviour is already on main. This feature adds the acceptance proof under the backlog test name and fixes a path only
if the proof finds one that breaks the rule. The proof is one new QTest slot, `freeTextLocalFirst`, in the existing studio
connection end-to-end program, registered as `backlog.cap_0073.ac01_route_free_text_request_local_model_`.

## Already on main (file and test)

- Local first: `src/gui/ai_connection.cpp:586-611` `StudioConnectionFlow::start` accepts the local search target, starts the
  loopback detection (MG-589, trigger `ai_accepted`) and opens the Claude dialog only when nothing is found
  (`onDetected`, line ~614) or when the person picks "Connect Claude instead" (`showOffer`, line ~626).
- Local is the default button: `src/gui/ai_connection.cpp` `LocalModelOfferDialog` constructor (~line 561):
  `use_->setDefault(true)`. (Since MG-4864 Cancel is the default button; see Clarifications 2026-12-30.)
- New settings store offline: `include/midigenesis/qt/providersettings.h:50` `ProviderChoice provider = ProviderChoice::Offline`.
- Proof today: `tests/gui/test_ai_connection_e2e.cpp:505` `localJourney` (ctest `test_ai_connection_e2e`) clicks the offered
  local button, then sends the brief prompt and checks the request reached the loopback mock only and
  `models->calls == 0` (Claude never contacted). It does not check the default button, Enter, fresh settings, a local
  failure or a stored Claude choice, and it is not registered under the backlog name.
- Cancel restores the earlier state with nothing contacted: `gui.r6_connect_cancel_restores_offer`
  (tests/gui/r6_connect_flow.cpp, MG-828); the new slot does not repeat it.
- Scenario 2 (the person picks Claude, then the brief goes to Claude) and scenario 3 (nothing sent before the key is
  confirmed): `claudeJourney` and `nothingContactedBeforeAcceptance` in the same program (ctest `test_ai_connection_e2e`),
  and `gui.r6_connect_local_not_ready_explained` for the not-ready path; the new slot does not repeat them.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio window tests only)

**Primary Dependencies**: mg_gui, mg_qtsupport, Qt6::Test (existing `mg_studio_tests` program)

**Storage**: the test's temporary settings.ini

**Testing**: QTest, offscreen, a scripted loopback HTTP stand-in (`MockHttpServer`, records requests) and the scripted
Claude model list (`MockModels`, counts calls)

**Target Platform**: Windows x64 (record); offscreen Qt on Linux and macOS

**Project Type**: desktop app; this change is a test (studio-window test)

**Performance Goals**: the slot finishes within the program's 300 s timeout

**Constraints**: zero outbound connections (loopback stand-ins on random ports), no spend, stand-ins never count as real
models

**Scale/Scope**: about 1-1.5 h; no split

## Design

The slot `freeTextLocalFirst` in `tests/gui/test_ai_connection_e2e.cpp`, built from `localJourney`'s set-up:

1. Before the window opens: `storedSettings(d).provider` is Offline in the fresh folder (FR-003).
2. Compose with AI; the `LocalModelOfferDialog` appears; the local model is offered and the Claude button
   is not default; Return and Esc choose nothing; the button of the local model connects it (FR-001).
3. The brief prompt is sent with the AI song flow: the loopback stand-in gets the plan request; the second loopback
   stand-in gets nothing; `models->calls == 0` (FR-002, SC-001).
4. A second plan request with the loopback stand-in scripted to fail (HTTP 500): the flow announces the offline fallback
   (online-offer mode Fallback, announcement shown), `models->calls` is still 0 and no Claude target is set (FR-004).
5. A second window on a settings folder that stores `ProviderChoice::Claude`: after start-up the stored choice reads back
   unchanged and nothing is contacted until the person acts (FR-005, SC-003).

Planted faults (each makes the slot fail; tried by hand once and named in the report, not left in the code):
- F1 `claude_->setDefault(true)` instead of `use_` (default choice is the cloud).
- F2 `openClaude()` called before the detection in `start`.
- F3 `ProviderChoice provider = ProviderChoice::Claude` as the settings default.
- F4 the fallback after a local failure switching the target to Claude.

If the slot fails on main without a plant, the failing path is fixed in `src/gui/ai_connection.cpp` in this feature (a
studio-window change) and reported.

Registration: in `tests/online_offer.cmake` beside the existing `test_ai_connection_e2e` properties, guarded by
`if(TEST test_ai_connection_e2e)`: `add_test(NAME backlog.cap_0073.ac01_route_free_text_request_local_model_ COMMAND
mg_studio_tests test_ai_connection_e2e freeTextLocalFirst)` with the same TIMEOUT 300 and offscreen ENVIRONMENT.

## Constitution Check

| Principle | Status |
|-----------|--------|
| Offline default; consent before the first remote call; no silent fallback or switch | PASS: the proof asserts each |
| Mocks never count as real models | PASS: stand-ins are marked mock |
| Zero outbound connections, no spend in tests | PASS: loopback stand-ins only |
| Qt-free core | PASS: no core change |
| GUI work is a studio-window change | PASS: test only; a fix, if any, stays in src/gui |
| Stored settings replay unchanged | PASS: FR-005 asserted |

Post-design re-check: PASS.

## Project Structure

```text
tests/gui/test_ai_connection_e2e.cpp   # new slot freeTextLocalFirst
tests/online_offer.cmake               # backlog test registration
src/gui/ai_connection.cpp              # only if the proof finds a breaking path
```

## Complexity Tracking

None.
