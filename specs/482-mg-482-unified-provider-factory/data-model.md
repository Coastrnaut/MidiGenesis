# Data model: MG-482 Unified provider factory

All state is in memory and owned per chain. Nothing is persisted by this feature.

## ProviderEntryPoint (enum)
`StudioComposeClaude`, `StudioComposeLocal`, `ComposerSession`, `ProviderStudioCheck`, `ModelsConnectionTest`, `SmokeTool`, `HybridRunTool`, `Test`.
Names are stable snake_case strings (`studio_compose_claude`, ...) used in observer records.

## ProviderChainOptions
| Field | Type | Rule |
|---|---|---|
| entry | ProviderEntryPoint | required |
| claude / local | optional adapter config | exactly one present, else `factory.adapter_config` |
| consentStore, consentRequest | pointer, optional | both or neither, else `factory.consent_incomplete` |
| privacy | optional PrivacyPolicy | default `defaultPrivacyPolicy()` |
| budget | optional BudgetLimits | default unlimited with `maxRateLimitRetries = 0`; invalid limits refuse (`budget.invalid_limits`) |
| prices, approver, accountLabel | price table, callbacks | passed to BudgetedProvider |
| accounts, accountNotices | shared AccountPool, sink | Claude only; a pool with a local config refuses (`factory.accounts_local`) |
| audit, auditTranscript | SessionAudit*, bool | null: the chain owns a hash-only audit |
| innerGuard | factory callback | wraps the adapter (used by the smoke tool's scope guard) |
| planModel/planMaxTokens | derived | from the adapter config, for `complete()` |

## ProviderChain
Owns, inner to outer: adapter, [inner guard], [failover], [gate], budget, privacy, audit recorder, validator.
Read-only accessors: `layers()` (names, outermost first, e.g. `validation, audit, privacy, budget, consent_gate, account_failover, adapter`), `entry()`, `adapter()`, `budgetLedger()`, `audit()`, `adapterElapsedMs()`.

## ChainRecord (observer)
`{entry, kind (ProviderKind), layers, mockAdapter}`. It contains no URL, credential, prompt or e-mail.

## Failure codes
`factory.adapter_config`, `factory.consent_missing`, `factory.consent_incomplete`, `factory.accounts_local`, `factory.adapter_null` (the test builder returned null), plus the budget's own `budget.invalid_limits`.
