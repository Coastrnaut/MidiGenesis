# Research: Fault-injection decorator (MG-656, R6-032)

## R1 Decorate, do not add a mock class
- Decision: wrap `ScriptedModelProvider` (owned) in `FaultInjectionProvider`.
- Rationale: ScriptedModelProvider, MockProvider, RecordingProvider and ReplayProvider already exist (Clarifications Q2); only the schedule is missing. Decorating keeps request validation and the authored-reply order in one place.
- Alternatives: a new scripted mock with built-in faults (duplicates reply logic; rejected by the prompt); faults inside ReplayProvider (would mix recorded and injected data; rejected).

## R2 Failure codes
- Decision: reuse real codes where a real path exists (`stream.incomplete` from the stream accumulator, `provider.timeout` from the Qt transport, `http.<status>` from HTTP classification); `mock.refusal` and `mock.uncertain_delivery` otherwise.
- Rationale: downstream handling (retry policy, advice, fallback) keys on the failure kind; codes stay recognisable and the `mock.` prefix marks injected-only events.
- Alternatives: all codes `mock.*` (would not exercise code-specific handling).

## R3 Simulated latency
- Decision: record the declared latency; never sleep or read a clock.
- Rationale: determinism (byte-identical records) and SC-004 (60000 ms declared, < 1 s wall time).
- Alternatives: real sleeps (slow, nondeterministic).

## R4 Uncertain delivery
- Decision: failure kind Network with `retryable = false`, delivery `uncertain`; the authored reply is consumed (the request is treated as possibly delivered).
- Rationale: matches the studio rule that uncertain requests are never resent automatically (online_offer `RequestOutcome::Uncertain`).

## R5 Factory registration
- Decision: `faultInjectionProviderFactory` returns `std::function<std::unique_ptr<ModelProvider>()>`, the type of `orchestration::ProviderFactory`.
- Rationale: the Qt `qt::ProviderFactory` is outside mg_core; the core already builds providers per job through this function type.

## R6 Network and cost
- Decision: none; in-process; 0 USD (Clarifications Q1, Q3). Capabilities are forced to `kind = mock`, `remote = false`, no credential, no consent.
