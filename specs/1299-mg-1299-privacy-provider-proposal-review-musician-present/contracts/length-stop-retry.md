# Contract: length-stop failure and Retry on click (MG-1299)

mg_core, include/midigenesis/orchestration/revision_request.h (namespace mg::orch).

```cpp
inline constexpr int kMaxRevisionRetries = 3;
inline constexpr std::size_t kMaxRevisionReasonBytes = 500;

// RevisionRequestView gains: std::string reason; std::string stopReason; std::optional<std::int64_t> outputTokens,
// reasoningTokens; int retries = 0; bool retryAvailable() const;

// Records the failed outcome of the open dispatch from a normalized provider response (resp.ok == false): code =
// resp.failure.code, reason = redacted message (<= 500 bytes), stop facts from resp.stopReason and resp.usage
// (reasoning tokens only when usage.reasoningReported). Errors: orch.revision.unknown, orch.revision.dispatch,
// orch.revision.reply (resp.ok is true), ws.service.read_only, ws.store.*.
Result<RevisionRequestView> finishRevisionDispatchFailed(ws::WorkspaceService& song, ws::IdGenerator& ids,
                                                         const RevisionDispatch& dispatch,
                                                         const ai::StructuredResponse& normalized, ws::UtcTime at);

// The person's Retry of a failed provider request: records revision.dispatch {retryOf: <failed result id>} before
// returning the work; the host sends it through its usual consent, budget, audit and guarded transport. Errors:
// orch.revision.not_permitted (agent), ws.service.read_only, orch.revision.unknown, orch.revision.route (offline),
// orch.revision.not_failed (any state but failed), orch.revision.retry_limit (3 retries made),
// orch.revision.consent, orch.revision.session, orch.revision.payload, ws.store.*.
Result<RevisionDispatch> beginRevisionRetry(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId,
                                            bool consentConfirmed, const TaskActor& actor, ws::UtcTime at);
```

`stateText()` for a failed request with a reason: "The request failed (<code>): <reason>. Retry sends it again only
when you choose." Without a reason (older records): unchanged MG-505 text.

No CLI or MCP name and no schema literal is added (optional members only).
