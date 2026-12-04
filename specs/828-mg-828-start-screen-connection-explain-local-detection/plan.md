# Implementation Plan: Start-screen connection: explain local detection, cancel restores the offer

**Branch**: `feat/mg-828-start-screen-connection` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/828-mg-828-start-screen-connection-explain-local-detection/spec.md`

## Summary

Close RP-178 F1-01 and F1-02 (`docs/lab/eng-support/bug-audit/area-1-first-run.md`). (1) The studio connection flow
passes the local detection result to the Connect Claude step: for every non-Found state the dialog's status line shows
that state's fixed sentence (`qt::detectStateText`) and two new buttons, "Open AI settings" and "Compose offline",
appear next to the key field. (2) The flow records the online-offer state at start and, on Cancel (Connect Claude
dialog or local-model offer) or on either new button, restores it through a new Qt-free core step
`OnlineOfferPolicy::withdraw(snapshot)` without an announcement; the Claude-accepted flag for the MG-590/591 key check
is restored to its pre-flow value. The start screen and File > Connect AI then read "Not connected ..." again. No
provider is contacted by either change (owner rule MG-585).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 Widgets for the studio
**Primary Dependencies**: mg_core (Qt-free; module `ai` holds the online-offer policy), mg_gui (Qt)
**Storage**: none new (the offer choice is stored by existing code paths only)
**Testing**: Qt Test under `QT_QPA_PLATFORM=offscreen` (mg_studio_tests runner) and a Qt-free core check program (mg_core_tests runner)
**Target Platform**: Windows x64
**Project Type**: desktop application + Qt-free core library
**Performance Goals**: n/a (UI state change only)
**Constraints**: mg_core Qt-free; zero outbound connections; no announcement on withdraw; no Debug build in the slot; no core preset build in the slot (B6, the lead's gate builds the core)
**Scale/Scope**: 1 core API addition, 3 GUI files, 2 test programs, 3 named ctests

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake presets + Qt 6 only | pass |
| II Local-first, offline, Qt-free core | withdraw() lives in `src/ai/online_offer.cpp` (mg_core, pure C++20); no network code added; tests use scripted detect runners and a scripted models port | pass |
| III Safe optional integrations | nothing accepted until the person accepts (MG-585); cancel removes an acceptance; no silent provider switch; no resend | pass |
| V Test-first | each named test is written first and fails before the change (recorded in evidence) | pass |
| VI Honest claims | mocks labelled; no claim beyond the tests | pass |
| VII Privacy | no key, prompt or e-mail in any new text; the detection sentences are fixed strings | pass |

Post-design re-check: unchanged (pass).

## Design

### (A) Core: `OnlineOfferPolicy::snapshot()` / `withdraw()` (`include/midigenesis/ai/online_offer.h`, `src/ai/online_offer.cpp`)

```text
struct OfferSnapshot { OfferMode mode; OfferChoice choice; std::optional<ProviderTarget> target; };
OfferSnapshot snapshot() const;
Status withdraw(const OfferSnapshot& before);
```

- `withdraw` restores mode, choice and target exactly; it never adds an announcement.
- Allowed only while the current mode is `Accepted` (the journey's own acceptance is pending). In `Connected`,
  `Fallback`, `Offline` or `Offered` it refuses with `offer.not_accepted` and changes nothing (connected and fallback
  have their own outcome; the others have nothing to withdraw).
- A snapshot in `Accepted` or `Connected` without a target refuses with `offer.invalid_snapshot`.
- Two acceptances inside one journey (local search target, then Claude) need nothing special: the snapshot was taken
  before the first.

### (B) GUI: `StudioConnectionFlow` (`src/gui/ai_connection.cpp`)

- `start()`: `before_ = policy.snapshot(); claudeBefore_ = c_->contactAllowedForClaude();` before the local-search accept.
- `onDetected(r)`: Found with offer -> `showOffer` (unchanged); otherwise `openClaude(qt::detectStateText(r.state))`.
- `openClaude(note)`: unchanged when `note` is empty; else `dialog_->showLocalDetection(note)` and connect the two new
  dialog signals.
- `withdraw()` helper: `policy_->withdraw(before_)`; when `!claudeBefore_` call `c_->withdrawClaudeAccepted()`.
- `cancelled()` (dialog Cancel / Escape, local-offer Cancel): `withdraw()` then outcome Cancelled.
- Open AI settings: close the dialog (finished handler disconnected first), `withdraw()`, outcome Cancelled, then the
  window's `AiConnectionWiring::openAiSettings()`.
- Compose offline: close the dialog, `withdraw()`, outcome Cancelled with `offlineChosen = true`.
- Failed paths (key refused, Claude unreachable) are unchanged.

### (C) GUI: `ConnectClaudeDialog` (`src/gui/connect_claude_dialog.{h,cpp}`)

- New `showLocalDetection(const QString& sentence)`: sets the status text (and its accessible description) and shows
  two hidden-by-default buttons, placed in the dialog's button row beside Cancel/Connect (one row below the key field,
  so the Tab cycle never jumps upward; MG-541 order rule of `test_round4_accessibility_gate`), `connectClaudeOpenAiSettings` ("Open AI &settings") and `connectClaudeComposeOffline`
  ("Compose &offline"), both with accessible names, not auto-default, in the tab order after Cancel.
- New signals `openAiSettingsRequested()` and `composeOfflineRequested()`.

### (D) GUI: outcome consumers

- `ConnectionOutcome` (`src/gui/ai_connection_flow.h`) gains `bool offlineChosen = false` (meaningful for Cancelled).
- `StartScreenDialog::onOutcome` (`src/gui/start_screen.cpp`): Cancelled with `offlineChosen` -> `composeOffline()`;
  otherwise `refresh()` as today (the restored mode now gives "Not connected ...").
- `StudioShell::connectAi` (`src/gui/studio_shell.cpp`): Cancelled with `offlineChosen` -> `chooseOffline()`, store
  the choice, post the announcement (or the existing one); plain Cancelled unchanged.
- `StudioAiConnection` (`src/gui/ai_connection.h`): `withdrawClaudeAccepted()` stores false.

### (E) Tests

- `core.r6_online_offer_withdraw`: `tests/core_standalone/r6_online_offer_withdraw_check.cpp`, registered in
  `tests/core/CMakeLists.txt` (prints `r6_online_offer_withdraw_check: OK`). Cases US3-1..5.
- `gui.r6_connect_local_not_ready_explained` and `gui.r6_connect_cancel_restores_offer`: one Qt Test program
  `tests/gui/r6_connect_flow.cpp` (file name outside the `test_*.cpp` glob so no unnamed duplicate is registered), two
  slots `localNotReadyExplained` and `cancelRestoresOffer`, registered in `tests/qt/CMakeLists.txt` with
  `COMMAND mg_studio_tests r6_connect_flow <slot>`, `QT_QPA_PLATFORM=offscreen`, `RUN_SERIAL`, `TIMEOUT 300`.
  Real `MainWindow` in studio2 shell over a temp dir; `StudioAiConnection::setDetectRunner` scripted per state
  (counts runs); `setModelsPortFactory` scripted MOCK models port (asserts 0 calls); provider-factory observer (asserts 0
  chains); no `QNetworkAccessManager` created by the flow.

### Test mapping

| Acceptance scenario | Named test |
|---|---|
| US1-1, US1-2 (five not-ready states, sentence + two buttons with accessible names) | `gui.r6_connect_local_not_ready_explained` |
| US1-3 (Compose offline -> offline, one announcement) | `gui.r6_connect_local_not_ready_explained` |
| US1-4 (Open AI settings -> settings open, offer restored) | `gui.r6_connect_local_not_ready_explained` |
| US1-5 (found path unchanged) | existing `test_ai_connection_e2e::localJourney` stays green |
| US2-1 (start screen Cancel -> offered, "Not connected", key check refuses) | `gui.r6_connect_cancel_restores_offer` |
| US2-2 (local-offer Cancel -> mode and provider restored) | `gui.r6_connect_cancel_restores_offer` |
| US2-3 (offline session, File > Connect AI, Cancel -> offline, no new announcement) | `gui.r6_connect_cancel_restores_offer` |
| US2-4 (zero outbound connections) | both GUI tests |
| US3-1..US3-5 | `core.r6_online_offer_withdraw` |

Each named test is run once before the implementation it guards and must fail (recorded in the evidence).

## Files

| File | Change |
|---|---|
| include/midigenesis/ai/online_offer.h, src/ai/online_offer.cpp | snapshot/withdraw (mg_core, Qt-free) |
| src/gui/ai_connection.cpp, src/gui/ai_connection.h | flow snapshot/restore, detection note, new buttons wiring, withdrawClaudeAccepted |
| src/gui/ai_connection_flow.h | `offlineChosen` |
| src/gui/connect_claude_dialog.h, .cpp | showLocalDetection, two buttons, two signals |
| src/gui/start_screen.cpp, src/gui/studio_shell.cpp | offlineChosen handling |
| tests/core_standalone/r6_online_offer_withdraw_check.cpp, tests/core/CMakeLists.txt | core test |
| tests/gui/r6_connect_flow.cpp, tests/qt/CMakeLists.txt | GUI tests |
| docs/lab/engineering/rounds/round3/ux/capability-map.md | capability rows for the two new controls (`ux.capability_map`) |

## Project Structure

### Documentation (this feature)

```text
specs/828-mg-828-start-screen-connection-explain-local-detection/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/connection-flow.md
└── checklists/
```

### Source Code (repository root)

As listed under Files; no new directories.

## Evidence

`.autonomy/evidence/MG-828/connection-flow.md`: command, exit code, log sha256 and revision of the test-count check and
the named-test run (plus the failing-first run of each named test), the full Release ctest counts after the final merge
of main, and the B6 note for the core-release build.

## Assumptions

- The core policy lives in `src/ai/online_offer.cpp` (mg_core module `ai`), not `src/core/online_offer.cpp` as the
  prompt's file list says; same boundary (mg_core, Qt-free). Reversible lead-style decision.
- The snapshot is explicit (taken by the flow) rather than kept inside the policy, so a cancelled journey started while
  already Accepted or Connected returns exactly to that state.
- Every non-Found state gets its sentence (including ConsentRequired, NotAllowed, Cancelled), not only the five named
  ones; the tests cover the five named in the scope.
- On a failed Connect (key refused, Claude unreachable) the Claude-accepted flag stays set: the person pressed Connect,
  and MG-590 Retry relies on it. Only the cancel paths and the two new buttons restore it.
- Core-release build and tests: skipped in the slot (B6, gate covers); the Qt-free rule is guarded by the configure-time
  mg_core link check and `governance.qt_free_core`.

## Known issues

- MEDIUM (analyze D1): the slot builds and tests Release only; Debug and the core-release build/tests are left to the
  lead's gate and CI per the owner rules of 2026-12-04 (gates skip Debug locally, CI keeps it) and B6.
- LOW (analyze C1): the File > Connect AI path of "Compose offline" (`offlineChosen` in the studio shell) has no direct
  test; the start-screen path is tested and both call the same policy step (`chooseOffline`).

## Complexity Tracking

No constitution violations.
