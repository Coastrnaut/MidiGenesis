# Research: MG-482 Unified provider factory

Sources and the full paraphrase table: [docs/round3/research/mg-482-unified-provider-factory.md](../../docs/round3/research/mg-482-unified-provider-factory.md) (S400-S403).

## R1 Current outbound paths (inspected at base ffcaa6c)

| Path | File | Layers today |
|---|---|---|
| Compose with Claude | src/gui/mainwindow.cpp `composeWithProvider` | AccountFailover → ClaudeMessagesProvider (consent check embedded in the config: epoch plus the per-session limit) |
| Compose with local LLM | mainwindow.cpp `composeWithLocalLlm` | OpenAiCompatibleProvider (`PlanProvider::complete`) |
| Composer session supplier (MG-221; feeds `orch::Coordinator`) | mainwindow.cpp `setProviderSupplier` | adapter, gated by ConsentGatedProvider in the panel |
| Provider studio check (MG-292) | src/gui/provider_studio.cpp `runProvider` | Privacy → Budget → [Failover] → adapter |
| Models connection test | src/gui/panels.cpp `ModelManager::testConnection` | OpenAiCompatibleProvider::complete |
| LM Studio model list | src/qt/localserver.cpp `listCompatibleModels` | guardedPostJson (GET). It also builds a temporary adapter only to read `requiresConsent` |
| Smoke / hybrid-run tools | tests/tools/*_lib.cpp | hand-built chains |
| MCP | src/mcp | no outbound: links only mg_core (ADR 0005); no network include |

**Decision**: migrate every row except the model list. The model list is a transport-level GET already inside the guarded transport and the service layer. It needs no model chain, so it is reworked only to drop the temporary adapter.

## R2 Chain order

**Decision**: validation → audit → privacy → budget → consent gate → failover → inner guard → adapter.
**Rationale**: This matches the order already used by the MG-181 smoke chain (recorder → audit → privacy → budget → consent → scope → adapter), which was the most complete chain in the repository. The audit wraps privacy, so it records the request as the caller built it, hashed. MG-180 records redacted text only when transcripts are enabled. The budget sits outside consent, so an unconsented request is checked against the budget but never reaches the adapter.
**Alternatives**: consent outermost, which would refuse before the budget is even checked. The order is invisible to the user and the smoke chain is already evidenced, so it was kept.

## R3 Consent source

**Decision**: the factory requires a gate (store and request) or an embedded check whenever the built adapter reports `requiresConsent`.
**Rationale**: `ConsentStore` has no mutex. Compose jobs build on worker threads and already use an embedded epoch check. Requiring one of the two sources keeps both working and makes "no consent source" impossible.

## R4 Budget default

**Decision**: when the caller gives no limits, use `BudgetLimits{}` with `maxRateLimitRetries = 0`.
**Rationale**: the default retries a 429 twice. Without this override, the compose paths would send more requests than they do today.

## R5 Account failover

**Decision**: reuse `mg::ai::AccountFailoverProvider` unchanged (it fails over only on 401/403, see S400). It is present only when the caller passes a pool. The composer session gets no pool, so it keeps its current behaviour (clarification Q1).

## R6 Architecture check

**Decision**: extend `scripts/arch_check.py` with regex "construct rules" over stripped code, in the same CTest `governance.architecture`.
**Alternatives**: a clang-based AST scan (rejected: not available in the standard-library-only checker); a CMake-level object-library isolation (rejected: tests and tools legitimately link the adapters).
