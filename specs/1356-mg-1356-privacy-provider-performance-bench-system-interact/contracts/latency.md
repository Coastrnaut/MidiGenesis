# Contract: latency excludes the key lookup (MG-1356)

- `StructuredResponse::credentialReadMs`: >= 0; set by `ClaudeMessagesProvider` and `OpenAiCompatibleProvider` on every
  result produced after their key read; summed by `AccountFailoverProvider` and the `BudgetedProvider` retry loop; passed unchanged by other decorators.
- `RecordingProvider` audit record: `latency_ms = max(0, span - credentialReadMs)`.
- `ProviderChain::adapterElapsedMs()` (Claude route): `max(0, span - credentialReadMs)`.
- Not written anywhere: the audit JSON, call identity and transcripts have no field for it.

Test of record: `backlog.cap_0070.ac01_start_latency_timer_after_credential`
(`mg_qt_tests test_provider_latency`).
