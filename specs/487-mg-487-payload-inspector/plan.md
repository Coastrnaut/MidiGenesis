# Implementation Plan: MG-487 Payload inspector

**Branch**: worktree branch (spec dir `487-mg-487-payload-inspector`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The predecessor MG-486 is done in this branch. MG-485 is deferred (it needs workspace persistence), and this feature does not use anything from it.

## Summary

MG-179 already builds payload previews (`previewClaudePayload`, `previewCompatiblePayload`) with the same body builders and the same `sanitizeRequest` as the real request. MG-487 adds four things:

1. **Exactness**: the Claude preview honours `stream` (it used to always build the non-streaming body). The preview carries the full request URL and the SHA-256 digest of the body, plus a helper `payloadDigest`.
2. **A preview from the chain**: `ProviderChain::previewPayload(req)` uses the chain's own adapter configuration and privacy policy, so the caller cannot preview with different settings than it sends with.
3. **Binding**: `PayloadApproval` (thread-safe, single-use) is armed from a preview. Both adapters call the configuration's `payloadGate(body, url)` immediately before `guardedPostJson`. On a mismatch, or when no approval exists, the request is refused with zero connections (`payload.mismatch`, `payload.not_approved`). `ProviderChainOptions::payloadApproval` installs the gate, and `ChainRecord::payloadBound` reports it.
4. **UI**: `PayloadInspectorDialog` (src/gui/payload_inspector.*) shows the rendered preview (`renderPayloadPreview`, pure text with masked credentials), the digest, and the sharing toggles, with Send and Cancel. The provider studio's persisted preference "Show the payload before sending" routes its check request through the inspector, with a test seam `setPayloadInspector`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Core/Network/Widgets
**Testing**: `tests/qt/test_payload_inspector.cpp` uses real adapters against the loopback `MockHttpServer`: byte identity, mismatch, no approval, reuse, policy-refused approval, streaming preview, secrets absent. A `tests/gui/test_provider_studio.cpp` case covers the studio opt-in through the inspector seam, the toggle re-render and cancel sending nothing. A dialog case covers accessible names and rendered text without secrets.
**Constraints**: preview performs no I/O and reads no credential (NFR-001); no change without an approval object (NFR-002)

## Constitution Check

- III (safe integrations, consent and minimised payload visible before sending): pass.
- V (test-first): red-phase build log before implementation. Planned.
- VII (privacy, no secrets in logs/UI): masked headers, redacted body, secrets test. Pass.
- Studio 2.0 ("actual payload preview"): pass.

Post-design: no violations.

## Design

```cpp
// llm.h
using PayloadGate = std::function<std::optional<mg::ai::ProviderFailure>(const QByteArray& body, const QString& url)>;
// LlmEndpointConfig::payloadGate, ClaudeConfig::payloadGate (trailing members; empty = no binding)

// payload.h
struct PayloadPreview { ... QString url; QString bodySha256; bool streaming = false; };
QString payloadDigest(const QByteArray& body);          // lowercase hex SHA-256
QString renderPayloadPreview(const PayloadPreview& p);  // human-readable; credentials masked; body pretty-printed when JSON
class PayloadApproval {
public:
    Result<bool> approve(const PayloadPreview& p);       // payload.policy_refused when !p.decision.allowed; payload.empty
    void clear();
    bool armed() const;
    std::optional<mg::ai::ProviderFailure> consume(const QByteArray& body, const QString& url);  // single use
    PayloadGate gate(std::shared_ptr<PayloadApproval> self);  // static helper: binds a shared approval
};

// provider_factory.h
ProviderChainOptions::payloadApproval (std::shared_ptr<PayloadApproval>)
ChainRecord::payloadBound
PayloadPreview ProviderChain::previewPayload(const mg::ai::StructuredRequest& req) const;
```

Adapters: the gate runs after every other local check (policy, consent, model, credential presence, cancellation) and immediately before `guardedPostJson`, so a refusal opens no connection. Its failure message is scrubbed like every other failure.

Studio: `StudioProviderPrefs::inspectPayload` (persisted, default false). When it is on, `runProvider` builds the chain with an approval, renders `previewPayload(req)`, and calls the inspector, which returns an `InspectorDecision {send, shareTitle, shareTrackNames}`. If the toggles changed, the studio rebuilds the request and chain with the new policy and shows the preview again, until the user sends or cancels. On send it arms the approval and sends. Cancel returns `Outcome::PayloadDeclined`, and nothing is sent.

## Project Structure

```text
include/midigenesis/qt/{llm,claude,payload,provider_factory,studioprefs}.h
src/qt/{llm,claude,payload,provider_factory,studioprefs}.cpp
src/gui/payload_inspector.{h,cpp} (new), src/gui/provider_studio.{h,cpp}
tests/qt/test_payload_inspector.cpp (new), tests/gui/test_payload_inspector_dialog.cpp (new)
docs/guides/provider-operations.md, docs/round3/research/mg-487-payload-inspector.md, docs/research/*
```

## Complexity Tracking

None.
