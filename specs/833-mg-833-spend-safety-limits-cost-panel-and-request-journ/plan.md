# Implementation Plan: Spend safety: limits, cost panel and request journal on every AI path

**Branch**: `feat/mg-833-spend-safety` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/833-mg-833-spend-safety-limits-cost-panel-and-request-journ/spec.md`

## Summary

Closes RP-178 F5-04, F5-05 and F5-06 (`docs/lab/eng-support/bug-audit/area-5-orchestration.md`).

1. **Limits on every chain (F5-04)**: one studio helper turns the saved Provider Studio preferences into the chain's
   in-memory limits (the stricter of each Provider Studio limit and an optional derived limit; rate-limit retries 0)
   and price table. The composer session supplier (`src/gui/mainwindow.cpp`, today no `o.budget`/`o.prices`, so
   `ProviderFactory::build` uses unlimited defaults at `src/qt/provider_factory.cpp:182-186`) and the AI song flow
   connection (`src/gui/ai_connection.cpp:268-273`, today MG-588 derived requests/tokens only) both use it. The flow's
   chain cache key gains the limits and prices, so a change of them rebuilds the chain for the next request.
2. **Spend recorded in the song (F5-05)**: with a song workspace attached, both chains bind the factory's existing
   `persistent_budget` layer (MG-485) to the song's provider ledger through a new Qt-free port that opens its own
   store connection for each ledger call on the calling (worker) thread. One record-only budget period per studio
   window ("studio <UTC start time>") groups the requests; the Cost and tokens panel (MG-463) already lists every
   period and attempt of the song's ledger, so it now shows them. The panel's empty-state text no longer claims zero
   spend; it says no AI request is recorded in this song.
3. **Every role request recorded before sending (F5-06)**: the ledger reservation + dispatch mark that
   `PersistentBudgetProvider` commits before the inner send is the write-ahead record of every request of those chains,
   single-request and tool-loop alike. `askProvider` (`src/orchestration/role.cpp`) now stamps the calling role on the
   request (`StructuredRequest::role`, never serialised or hashed), and the persistent layer records that role instead
   of the chain's default binding role. A record that cannot be saved refuses the send
   (`budget.persistent_unavailable`, nothing sent). The studio runs ledger recovery
   (`ProviderBudgetLedger::recoverInterrupted(label)`, a new per-period overload; the ledger-wide recovery was never called
   in product code) for its own `studio ...` periods when a song workspace is attached (attempts reserved for
   request-journal intents, MG-494, keep waiting for the person's explicit send),
   so a request whose answer was never recorded is flagged uncertain on reopen, stays charged and is never resent.
   The composer session refuses to start provider work while `StudioDocument::criticalPersistenceAvailable()` is false
   (status names the save failure; nothing sent).

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), Qt 6 for the studio only
**Primary Dependencies**: mg_core (ai, orchestration, workspace), mg_qtsupport (studio prefs, provider factory), mg_gui (main window, composer session, AI connection, cost panel, document)
**Storage**: the song workspace's existing provider ledger tables (MG-485 migration 0002); no migration
**Testing**: CTest; core check via `mg_core_tests` (Qt-free); GUI checks via `mg_studio_tests` (QtTest, offscreen)
**Target Platform**: Windows 11 x64
**Project Type**: desktop application + Qt-free core library
**Performance Goals**: none new (one ledger connection open per ledger call, three per request; requests take seconds)
**Constraints**: mg_core Qt-free; offline default; zero outbound connections; no automatic resend; no credentials, prompts or answers in ledger rows or evidence
**Scale/Scope**: ~8 source files, 1 new core class, 1 new studio helper, 3 named tests

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets, Release only in the slot (gate compiles Debug and the core). PASS
- II Local-first, offline, deterministic core: scripted providers, no network; new code in ai/orchestration/workspace stays Qt-free. PASS
- III Safe optional integrations: limits and recording add refusals only; no silent fallback, no provider switch, no resend (rate-limit retries stay 0). PASS
- V Test-first: each named test is written first and shown failing on the pre-feature code (evidence file). PASS
- VI Honest quality: costs labelled estimates from the person's prices; unknown cost stays unknown; mocks labelled mock. PASS
- VII Privacy/provenance: ledger rows hold labels, role, provider kind, model, token counts and cost estimates only. PASS
- Studio 2.0 (Round 3): save before requests (ledger record before send), pause on save failure, uncertain on reopen, no auto-resend. PASS

## Project Structure

### Documentation (this feature)

```text
specs/833-mg-833-spend-safety-limits-cost-panel-and-request-journ/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/spend-safety.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h          # StructuredRequest::role (ledger label only; never serialised or hashed)
include/midigenesis/ai/budget.h, src/ai/budget.cpp           # stricterLimits(a, b)
include/midigenesis/workspace/provider_budget.h, src/workspace/provider_budget.cpp
                                           # OpenOnUseBudgetPort; reservation role from the request
src/orchestration/role.cpp                 # askProvider stamps prov.role on the request (both paths)
include/midigenesis/qt/studioprefs.h, src/qt/studioprefs.cpp # studioChainLimits(prefs, derived)
src/gui/mainwindow.h/.cpp                  # applySpendSafety(o, role, derived), spend period label
src/gui/ai_connection.cpp                  # flow chain: limits, prices, ledger binding, cache key
src/gui/composer_session.cpp               # refuse provider start while saves fail
src/gui/document.cpp                       # ledger recovery on attach (writable workspaces)
src/gui/cost_token_panel.cpp               # empty-state text no longer claims zero spend
tests/r6/spend_safety/role_request_journalled_check.cpp      # core.r6_role_request_journalled
tests/r6/spend_safety/test_spend_safety.cpp                  # gui.r6_composer_respects_session_limits, gui.r6_cost_panel_shows_spend
tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt           # registration
```

Note: the prompt names `src/ai/provider_factory.cpp`; the factory lives in `src/qt/provider_factory.cpp` and needs no
change (its `budget`, `prices` and `persistentBudget` options already exist). `src/gui/provider_studio.cpp` keeps its
own test request path; it shares `qt::budgetLimitsFor`/`priceTableFor` through the new helper only by the same
functions (no behaviour change there).

## Test design

- `core.r6_role_request_journalled` (Qt-free, `mg_core_tests`): temp SQLite song store; `OpenOnUseBudgetPort` over it;
  `PersistentBudgetProvider` over a probe provider over `ScriptedModelProvider`; `askProvider` single-request path
  (no tools) with `prov.role = "lead_composer"`. Cases: (a) at the probe's send, the ledger has one attempt, state
  dispatched, role lead_composer; afterwards completed with reported tokens and the cost from the price table;
  (b) opener fails before sending: 0 scripted sends, the answer failure names `budget.persistent_unavailable`
  (nothing sent); (c) opener fails from the settle call on: attempt left dispatched; `recoverInterrupted()` returns 1
  and the attempt is uncertain, charged at its reservation, no second send. Plus `stricterLimits` table.
- `gui.r6_composer_respects_session_limits` (offscreen; MainWindow with a mock adapter builder, fake key, settings in a
  temp dir): (1) price row + cost limit below one request's worst case: 0 adapter sends, status/provenance shows a
  budget refusal; (2) max requests 1, calls 4: exactly 1 send; (3) unlimited: > 1 send (control); (4) AI song flow
  connection: built chain refuses beyond the Provider Studio request limit and is rebuilt after the limit changes;
  (5) save failure (statement hook on the attached workspace, as test_studio_autosave): composer start refused,
  0 sends, status names the save failure.
- `gui.r6_cost_panel_shows_spend` (offscreen; MainWindow with `workspaceDir`): composer session with calls 2 and a
  scripted provider reporting usage, prices set: ledger has 2 attempts; panel attempts table 2 rows; totals contain the
  sum formatted by `formatCostMicros`; no "Nothing has been spent". Reopen with a planted dispatched attempt: panel
  shows state uncertain. Keyboard/screen-reader names of the panel's controls checked.

## Assumptions

- Session = one provider connection (Clarification Q3): the composer chain is built per session run; the flow chain
  until its settings or limits change. A shared studio-wide running total is out of scope.
- The ledger period is record-only (limits 0 in the ledger); the person's limits are enforced by the chain's budget
  layer from the Provider Studio values, so a changed limit never meets a stale durable limit.
- Period label: `studio <yyyy-MM-dd HH:mm:ss>Z` per main window (UTC, printable, no '@', '/' or '\\'); currency from
  the price row. Default binding role: `composer_session` / `ai_song_flow`; a role request overrides it with its role.
- Provider profile in the ledger row: the provider kind name (`claude`, `local_compatible`), an opaque label.
- The port opens one connection per ledger call (reserve, mark dispatched, settle) with a mutex, so worker threads
  never share a connection; no cache.
- Ledger recovery on attach runs only for a writable workspace (read-only openers skip it) and only for the studio's
  own `studio ...` periods (found by the actually failing fault tests test_crash_before_dispatch/after_dispatch, which
  keep journal-linked reservations open across reopen by design). The studio's workspace
  lock (one writer process) makes marking open attempts uncertain at open safe.
- Legacy file mode (no workspace): limits still apply; no ledger binding.
- Tests live in `tests/r6/spend_safety/` (MG-832 layout), registered from tests/core and tests/qt CMakeLists.

## Error semantics

No new failure or exit codes: limits reuse the budget layer's `budget.<dimension>` codes of `BudgetedProvider`
(`budget.requests`, `budget.cost`, `budget.total_tokens`, ...; LimitExceeded, "nothing was sent"), recording failures
reuse `budget.persistent_unavailable` and `budget.persistent_refused`; the composer start refusal is a status text.
Record privacy (FR-012) is enforced by the ledger's existing label validation (`ws.budget.text`).

## Known issues

- (analyze C1, MEDIUM) The role stamp on tool-loop turns (FR-009) is not covered by a named test; the tool loop
  sends copies of the stamped request, and the single-request path is tested.

- The two entry points (composer session, AI song flow) are limited separately (Assumptions).
- The panel's cap table shows "no limit" for the record-only period; the limits live in Provider Studio (the panel's
  note says where limits are set).

## Complexity Tracking

None.
