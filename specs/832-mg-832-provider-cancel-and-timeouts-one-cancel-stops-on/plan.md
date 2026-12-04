# Implementation Plan: Provider cancel and timeouts: one cancel stops one request, paid answers are kept

**Branch**: `feat/mg-832-provider-cancel-timeouts` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/832-mg-832-provider-cancel-and-timeouts-one-cancel-stops-on/spec.md`
**MG id**: MG-832 (R6-256), Round 6 end-user fixes (RP-178 F5-01, F5-02, F5-03; `docs/lab/eng-support/bug-audit/area-5-orchestration.md`).

## Summary

Three fixes, scripted providers only:

1. **Per-request cancel (F5-01)**. `ModelProvider` gains `virtual void resetCancel() {}` ("the cancel was consumed by the
   request it stopped; the next request may be sent"). `BudgetedProvider::send` consumes its cancelled flag when the
   send ends (`cancelled_.exchange(false)`, on every return path) and then calls `inner_.resetCancel()`, so the
   adapter's own sticky flag (Claude, OpenAI-compatible, scripted mock, fault-injection mock) is cleared too. Every
   decorator that forwards `cancel()` also forwards `resetCancel()`; `ProviderChain::send` resets its top layer after a
   send during which it was cancelled. A cancel with nothing in flight is consumed by the next request (refused,
   nothing sent), which keeps the press-Cancel-before-the-worker-starts race safe. Nothing is ever resent.
2. **Composer cancel (F5-02)**. `ComposerSessionService` keeps one `orch::CancellationSignal` per run and binds the
   run's provider through the existing `CancellationSignal::bindProvider` (`ProviderBinding`, cancellation.cpp). `cancel()`
   and the destructor (window close) trip the signal after `Coordinator::cancel`, so the request in flight is cancelled
   in the provider chain; the run returns within 2 s when the provider honours cancel. While the run winds down the
   status says "Cancelling: waiting for the provider to stop; a request already sent may be charged"; when it finishes
   after an in-flight cancel the status says the request's outcome is unknown, it may be charged and it is not resent.
   A tiny in-flight tracker decorator in composer_session.cpp (wrapping the run's provider) tells whether a request was
   in flight at the cancel. The budget ledger records the stopped request as sent with worst-case cost (existing
   `recordResult` path: a Cancelled failure that is not "before request" counts as sent). The role records the failure
   as "cancelled in flight: outcome unknown (may be charged); not resent" in its provenance fallback reason (run log).
3. **Deadlines and late answers (F5-03)**. `ProviderBudget::maxMillis` default becomes `kRoleDeadlineMs = 300000`
   (>= 120 s Claude, >= 300 s LM Studio preset `kLocalDefaultTimeoutMs`). An ok answer later than `maxMillis` is kept:
   `Provenance` gains `lateMillis` (0 = on time; set to the answer time when later than the deadline); the label appends
   "; late answer kept (N ms, deadline M ms)" and the JSON gains `lateMillis` only when non-zero (existing provenance
   fixtures keep their bytes). The tool-loop guard no longer turns a late ok turn into a `budget.time` timeout; it
   records the latest turn time and the role marks the result late. `ProviderBudget` gains an optional injected clock
   `std::function<std::int64_t()> nowMs` (null = steady clock) so the 90 s answer is simulated without waiting.
   Tokens are in provenance usage; cost is in the budget ledger attempt of the same send.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), Qt 6 for the studio only
**Primary Dependencies**: mg_core (ai, orchestration), mg_qtsupport (qt adapters, provider factory), mg_gui (composer session)
**Storage**: none new (budget ledger in memory; composer session persistence unchanged)
**Testing**: CTest; core checks via `mg_core_tests` runner (Qt-free); GUI check via `mg_studio_tests` runner (QtTest, offscreen)
**Target Platform**: Windows 11 x64
**Project Type**: desktop application + Qt-free core library
**Performance Goals**: Cancel/close return within 2 s (SC-002)
**Constraints**: mg_core Qt-free; offline default; zero outbound connections; no automatic resend; no credentials in evidence
**Scale/Scope**: ~15 one-line decorator forwards, 4 source files with logic changes, 3 tests

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets, Release only in the slot (gate compiles Debug). PASS
- II Local-first, offline, deterministic core: scripted providers, no network; core stays Qt-free (ai, orchestration). PASS
- III Safe optional integrations: no silent fallback or provider switch; no automatic resend (cancelled request never re-issued). PASS
- V Test-first: each named test is written first and shown failing on the pre-feature code (evidence file). PASS
- VI Honest quality: mock providers labelled mock; no claim of real-model behaviour. PASS
- VII Privacy/provenance: no prompt text or credentials logged; provenance gains only a timing number. PASS
- Studio 2.0: no-resend kept; uncertain requests named in status and charged at worst case in the ledger. PASS

## Project Structure

### Documentation (this feature)

```text
specs/832-mg-832-provider-cancel-and-timeouts-one-cancel-stops-on/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cancel-and-late-results.md
├── checklists/requirements.md, checklists/build-gui.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h            # ModelProvider::resetCancel; ScriptedModelProvider clears its flag
include/midigenesis/ai/budget.h, src/ai/budget.cpp   # per-request consumption of the cancel
include/midigenesis/ai/{audit,keyfile,privacy,fault_injection_provider}.h   # forward resetCancel
include/midigenesis/workspace/{provider_audit,provider_budget,provider_pause}.h  # forward resetCancel
include/midigenesis/orchestration/parallel_roles.h, src/evolution/comparative_benchmark.cpp  # forward resetCancel
include/midigenesis/qt/{claude,llm,consent,provider_factory}.h, src/qt/provider_factory.cpp  # adapters clear; chain resets
include/midigenesis/orchestration/role.h, src/orchestration/role.cpp  # deadline default, injected clock, late results
src/gui/composer_session.h, src/gui/composer_session.cpp  # cancel signal + provider binding, status, tracker
tests/r6/provider_cancel/slow_provider.h      # scripted slow provider (programmable delay, cancel observation)
tests/r6/provider_cancel/cancel_is_per_request_check.cpp   # core.r6_cancel_is_per_request
tests/r6/provider_cancel/role_late_answer_kept_check.cpp   # core.r6_role_late_answer_kept
tests/r6/provider_cancel/test_composer_cancel_stops_request.cpp  # gui.r6_composer_cancel_stops_request
tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt  # registration
tests/unit/test_orch_lead_composer.cpp        # old "late answer discarded" assertion updated to the new rule
```

Used without change: `src/orchestration/cancellation.cpp` (`CancellationSignal::bindProvider` is the existing
ProviderBinding), `src/gui/ai_song_flow.cpp` (its Cancel calls `inFlight_->cancel()` and `ComposerSessionService::cancel`,
both fixed underneath; no edit needed, which also avoids overlap with MG-828/833). `src/gui/ai_connection.cpp` is not
touched (MG-828 edits it).

**Structure Decision**: fix at the provider layers (core) so every studio entry point that shares a cached chain
(AI song flow, context actions, role generation) benefits; composer wiring stays in composer_session.cpp.

## Test design

- `core.r6_cancel_is_per_request` (Qt-free): `SlowScriptedProvider` (blocks until released or cancelled; counts sends
  and cancels; sticky own flag like the real adapters) behind `BudgetedProvider` with prices. Cases: (a) cancel in
  flight from another thread -> first send Cancelled, provider saw cancel; second send reaches the provider and is ok
  (sends == 2); (b) cancel while idle -> next send refused "nothing was sent" (sends unchanged), the one after is sent;
  (c) send count equals requests made (no resend); (d) through decorators (`AuditedProvider`-style forwards) the reset
  reaches the adapter. Fails before: second send refused `budget.cancelled`.
- `core.r6_role_late_answer_kept` (Qt-free): `askProvider` over `BudgetedProvider` over a scripted provider answering
  ok with reported usage; the injected clock advances 90 000 ms during the send. Cases: default deadline (>= 300 000)
  -> ok, source Mock, usage tokens, ledger attempt sent with known cost, `lateMillis == 0`; deadline 60 000 -> still ok,
  `lateMillis == 90000`, label contains "late answer kept"; tool-loop turn late -> kept; `kRoleDeadlineMs >= 300000`.
  Fails before: fallback "time budget exceeded".
- `gui.r6_composer_cancel_stops_request` (offscreen, TIMEOUT 120): composer service with `startFromPlanText(..., useProvider,
  provider)` where provider = `BudgetedProvider` over `SlowScriptedProvider` (would block 30 s). Cases: Cancel after the
  send started -> `!isRunning()` within 2 s, provider saw cancel, status names unknown outcome / may be charged / not
  resent; a new session starts and its first request reaches the provider; destroying a running service returns
  within 2 s and the provider saw the cancel; Cancel button has an accessible name and keyboard focus. Fails before:
  the run waits for the provider's 30 s.

## Assumptions

- A cancel with nothing in flight is consumed by the next request (refused, nothing sent). Recommended option: safe
  against the click-before-start race; documented in spec Assumptions.
- `resetCancel` is a no-op by default; decorators in tests/tools (hybrid_run, provider_smoke, real_validation) are not
  changed (tool-only paths; their inner BudgetedProvider still consumes its own cancel).
- Concurrent sends on one BudgetedProvider are not used by the studio; the reset is done only when this send observed a
  cancel (`exchange(false)`), so an unrelated idle send does not clear anything.
- The composer status texts are plain text (non-colour cue) in the existing status label (accessible name unchanged).
- Evidence: `.autonomy/evidence/MG-832/provider-cancel.md` (commands, exit codes, log sha256, revision, red-before runs).

## Error semantics

No new failure codes or exit codes (contract item 6): cancels reuse `budget.cancelled` (refused before sending) and
`provider.cancelled` (stopped in flight); a late ok answer is not a failure.

## Known issues

- (analyze A1, MEDIUM) The 2 s bound is measured against a provider that would block 30 s, so the margin is large;
  a load-related timeout in the full ctest is rerun alone and both counts are reported.
- (analyze U1, MEDIUM) The audit's proposed gui.ai_flow_cancel_then_retry is not a named test here; the AI song flow
  shares the fixed provider layers (core.r6_cancel_is_per_request) and test_ai_song_flow stays green (T012).
- (analyze I1, LOW) The core-release build and tests are skipped in the slot (B6); the lead's gate covers them.
- F5-04/05/06 (cost limits, ledger wiring, composer journal) stay for MG-833 and later.
- A provider that ignores cancel (no adapter here does) still delays the close until its own timeout.

## Complexity Tracking

None.
