# Implementation Plan: MG-482 Unified provider factory

**Branch**: `482-mg-482-unified-provider-factory` (worktree branch) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/482-mg-482-unified-provider-factory/spec.md`

**Dependency divergence**: The predecessor MG-481 is pending. This feature is moved forward as a P0 provider-pipeline prerequisite (autocreator.md section 7). It is independent of the agent-visualization work.

## Summary

Add `mg::qt::ProviderFactory` (service layer, `include/midigenesis/qt/provider_factory.h` and `src/qt/provider_factory.cpp`). It is the only production construction site of `ClaudeMessagesProvider` and `OpenAiCompatibleProvider`. It returns an owning `ProviderChain`, outermost layer first:

validation → audit (MG-180 `RecordingProvider`) → privacy (MG-179 `PrivacyFilteredProvider`) → budget (MG-176 `BudgetedProvider`) → consent gate (MG-171 `ConsentGatedProvider`, when a store is given) → account failover (key-file `AccountFailoverProvider`, Claude with a pool only) → optional inner guard → adapter, whose guarded transport enforces MG-139/MG-170.

MainWindow owns one factory and passes it to ModelManager and ProviderStudio. All five studio entry points and both developer tools are migrated onto it. `scripts/arch_check.py` gains source-pattern "construct rules" (ADR 0007), registered under the existing CTest `governance.architecture`, with negative tests in `tests/scripts/test_arch_check.py`.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 standard library for the checker
**Primary Dependencies**: Qt 6 Core/Network (service layer only); the existing mg_core provider contract
**Storage**: none (budget ledger and audit are kept in memory per chain; durable storage is MG-485+)
**Testing**: QtTest (`tests/qt/test_provider_factory.cpp`, `tests/gui/test_provider_entrypoints.cpp`) and Python unittest (`tests/scripts/test_arch_check.py`)
**Target Platform**: Windows x64 desktop
**Project Type**: desktop app + libraries
**Performance Goals**: building a chain does no I/O and takes negligible time compared with a network request
**Constraints**: core stays Qt/network-free; no real provider contact in tests; no change to user-visible behaviour
**Scale/Scope**: 5 studio entry points, 2 dev tools, 1 checker extension

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass: the factory lives in mg_qtsupport. mg_core is not changed. |
| III Safe optional integrations | Pass, strengthened: consent, budget, privacy, cancellation and no hidden fallback become structural for every path. |
| V Test-first | Plan: a red-phase build log of the new tests before the factory exists. |
| VI Honest quality | Mocks are labelled mocks. No real-provider claims. |
| VII Privacy | The privacy filter now applies to all paths. Records carry no secrets or prompts. |
| Studio 2.0 "common consent/security/budget pipeline" | Pass: this feature is that pipeline. |

No violations. The Complexity Tracking table is empty.

## Design

### Interfaces (see contracts/provider-factory.md)

- `enum class ProviderEntryPoint { StudioComposeClaude, StudioComposeLocal, ComposerSession, ProviderStudioCheck, ModelsConnectionTest, SmokeTool, HybridRunTool, Test }` plus `entryPointName()`.
- `struct ProviderChainOptions` holds: entry, `std::optional<ClaudeConfig> claude`, `std::optional<LlmEndpointConfig> local`, consent store and request, privacy policy, budget limits/prices/approver/accountLabel, account pool and notice sink, audit pointer and transcript flag, inner guard.
- `class ProviderChain : public mg::ai::ModelProvider, public mg::ai::PlanProvider` owns the layers. It exposes `layers()`, `entry()`, `adapter()`, `budgetLedger()`, `audit()`, `adapterElapsedMs()`, and a `complete()` with the exact semantics of `OpenAiCompatibleProvider::complete` (configured model and maxTokens). Plan callers therefore keep their behaviour.
- `class ProviderFactory`: `build(ProviderChainOptions) const -> Result<std::unique_ptr<ProviderChain>>`. It has a test seam `setAdapterBuilder(AdapterBuilder)` and an observer `setObserver(...)`. The observer is called under a mutex, so `build` is safe to call from job threads.

### Consent (MG-171), unchanged semantics

After construction, the factory checks the adapter's `capabilities().requiresConsent`. Construction performs no I/O and creates no network objects.

- If consent is required and there is neither a gate (store and request) nor an embedded `consent` check in the config, `build` returns `factory.consent_missing`. The adapter is destroyed and nothing is sent.
- Loopback local endpoints do not require consent (unchanged).
- Compose jobs build their chain on the job thread with the embedded epoch/limit check, exactly as today. They never touch the GUI-owned `ConsentStore`, which is not thread-safe.
- The composer-session supplier builds on the GUI thread with a gate.

### Behaviour preservation per entry point

| Entry point | Before | After |
|---|---|---|
| Compose with Claude (job thread) | failover → adapter (consent embedded) | validation → audit → privacy → budget(unlimited, 0 retries) → failover → adapter |
| Compose with local (job thread) | adapter | validation → audit → privacy → budget → adapter |
| Composer session (GUI thread; coordinator uses it on a worker) | adapter (the panel adds a gate) | validation → audit → privacy → budget → gate → adapter (the panel's own gate is kept: a duplicate gate with the same store/request is a harmless no-op) |
| Provider studio check | privacy → budget(call) → [failover] → adapter | validation → audit → privacy → budget(call) → [failover] → adapter |
| Models connection test | adapter.complete | chain.complete (same model, maxTokens, messages) |
| Smoke tool Claude | rec → audit → privacy → budget → gate → scope guard → adapter | rec → chain(validation → audit(theirs) → privacy → budget → gate → inner guard(scope) → adapter) |
| Smoke tool local, hybrid run | (rec) → privacy → adapter | rec → chain(... → budget(unlimited, 0 retries) → adapter) |

`BudgetLimits{}` defaults `maxRateLimitRetries = 2`. The factory's default sets it to 0, so no entry point gains retries.

### Architecture rule (contracts/architecture-rules.md)

`docs/architecture/dependency-rules.json` gains `construct_rules`. Each rule has: id, ADR, paths, allow-list and regex patterns, matched on comment- and string-stripped code lines.

- `provider-adapter-factory-only`. Paths: src and tests/tools. Allowed: src/qt/provider_factory.cpp, src/qt/claude.cpp, src/qt/llm.cpp. Patterns: declaration, temporary or brace construction, `new`, and `make_shared`/`make_unique` of either adapter.
- `network-objects-transport-only`. Paths: src, include and tests/tools. Allowed: src/qt/llm.cpp. Patterns: `QNetworkAccessManager`, `QNetworkRequest`, `QNetworkReply`, `QTcpSocket`, `QSslSocket`, `QUdpSocket`, `QLocalSocket`.

ADR `0007-unified-provider-factory.md` lists both rules. `check_adrs` also covers construct rules.

### Thread and transaction boundaries

The factory and chains are not shared across threads. Each job builds its own chain. The observer is mutex-protected. There are no database transactions (no storage).

## Project Structure

```text
include/midigenesis/qt/provider_factory.h     (new)
src/qt/provider_factory.cpp                   (new; only construction site)
src/qt/localserver.cpp                        (no temporary adapter for the consent check)
src/gui/mainwindow.{h,cpp}                    (owns the factory; compose paths, session supplier)
src/gui/panels.{h,cpp}                        (ModelManager::testConnection via the factory)
src/gui/provider_studio.{h,cpp}               (runProvider via the factory)
tests/tools/provider_smoke_lib.cpp, hybrid_run_lib.cpp (via the factory)
tests/qt/test_provider_factory.cpp            (new: layers, order, consent, failover, budget, audit, validation)
tests/gui/test_provider_entrypoints.cpp       (new: every studio entry point goes through the factory)
scripts/arch_check.py, tests/scripts/test_arch_check.py, docs/architecture/dependency-rules.json, docs/architecture/adr/0007-unified-provider-factory.md
docs/guides/provider-operations.md            (pipeline section)
```

**Structure Decision**: existing module layout; the service layer holds the factory, the studio consumes it.

## Complexity Tracking

None.
