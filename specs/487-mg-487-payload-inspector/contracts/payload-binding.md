# Contract: payload binding (MG-487)

- `PayloadGate` is declared in `include/midigenesis/qt/netpolicy.h` (next to `ConsentCheck`), because both `ClaudeConfig` (claude.h) and `LlmEndpointConfig` (llm.h) carry it and claude.h does not include llm.h (convergence T016).
- `PayloadGate(body, url)`: called by `ClaudeMessagesProvider::send` and `OpenAiCompatibleProvider::send` after all local checks and immediately before the guarded transport. A returned failure is returned to the caller unchanged (scrubbed), and no connection is opened.
- Failure codes (failure kind `PolicyRefused`, not retryable): `payload.not_approved`, `payload.mismatch`. `approve` errors: `payload.policy_refused`, `payload.empty`.
- `ProviderChain::previewPayload(req)`: equal to `previewClaudePayload(chainConfig, req, chainPolicy)` / `previewCompatiblePayload(...)`. `body` is byte-identical to what the adapter transmits for `req`.
- `renderPayloadPreview(p)`: contains destination, provider, model, policy decision, digest, headers (as stored, credentials already `[REDACTED]`), body (JSON pretty-printed), redaction counts and the retention summary. It contains no credential.
- UI: `PayloadInspectorDialog` with object names `payloadInspectorText`, `payloadShareTitle`, `payloadShareTrackNames`, `payloadSend`, `payloadCancel`; each control has an accessible name.
