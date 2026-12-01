# Contract: MG-496 Provider integration gate

Test executable `test_provider_integration_gate` (CTest name equal). Slots (each independent, each on its own
temporary project file):

| Slot | Proves |
|---|---|
| `offlineNeedsNoNetwork` | FR-001/002: native generation, transport counters unchanged |
| `claudeRequestConsentRevokeAndDurability` | US1 AC2, AC3, AC5: linked charge once, audit row, proposal; revoke refuses before the adapter; fingerprint equal after reopen; read-only reopen writes nothing |
| `pauseThenSwitchToLocal` | US1 AC4: 429 pause, person switch with consent, one request at the new provider, none retried at the old |
| `curatedToolLoopClaude` / `curatedToolLoopQwen` | US2 AC1, AC2, AC4, AC7: offered tools only, staged proposal, main unchanged, bounds, audit with tool names, one ledger row per send |
| `toolLoopLockAndGrantChecks` | US2 AC2, AC3: propose on a locked track refused; a role without the propose grant cannot propose |
| `toolLoopNeverBypassesConsentOrBudget` | US2 AC5, AC6: revocation and budget exhaustion between turns stop the loop before the adapter and before any further tool |
| `gateReport` | US3: report line with separate network and model evidence, real smoke owner-pending |

Every provider is a scripted mock via `ProviderFactory::setAdapterBuilder`; no real adapter is constructed.
