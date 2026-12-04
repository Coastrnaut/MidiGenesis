# Research: Pinned model id in audit and run records (MG-657)

## R1 Where pinning lives today
- Decision: reuse `selectPinnedModel` / `ClaudeConnector::setPinnedModel` (src/ai/claude_connect.cpp:270-290, 416-424) unchanged.
- Rationale: merged and tested (`core.claude_connect`); a pinned id not listed fails with `connect.pinned_unavailable`, never falls back.
- Alternatives: re-implementing selection in the audit layer (rejected: duplicate logic).

## R2 Where the fields land
- Decision: per-record fields in `AuditRecord` stamped by `RecordingProvider` from a session-level `SessionAudit::modelSelection`.
- Rationale: `RecordingProvider` is the single recording point of every provider chain (src/qt/provider_factory.cpp:323); a session-level value needs one assignment per run.
- Alternatives: a field per request (`StructuredRequest`) (rejected: widens the provider contract for every adapter).

## R3 Enforcing "pinned id for every call"
- Decision: `RecordingProvider` refuses a request whose model differs from the pinned id before forwarding; records `pin_held: false`.
- Rationale: makes the failure both impossible to send and detectable in the record; no new code (reuses `connect.pinned_unavailable`).
- Alternatives: record-only detection (rejected: a wrong call would still be sent and billed).

## R4 Capability probe
- Decision: `capability_probe: not_probed` always.
- Rationale: provider.h documents that MidiGenesis sends no probe request; capabilities are declared (Models API or capability table, model_parameters.cpp).
- Alternatives: adding a probe call (rejected: outbound request, spend, out of scope).

## R5 Format version
- Decision: keep audit format 2, additive fields with defaults on read.
- Rationale: same practice as `requested_model` (fix 2026-12-03); avoids refusing format-2 files written before this feature.
