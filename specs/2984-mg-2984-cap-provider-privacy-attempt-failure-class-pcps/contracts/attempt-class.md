# Contract: attempt response class (MG-2984)

```text
AttemptResponseClass classifyAttemptResponse(const StructuredResponse& r, std::string_view requestedModel, std::int64_t elapsedMs);
Json attemptResponseClassToJson(const AttemptResponseClass& c);
std::string_view attemptClassName(AttemptClass c);
```

JSON object keys: class, served_model, requested_model, runtime {kind, mock, provider, elapsed_ms}, visible_bytes, tool_calls,
stop_reason_raw, failure_kind, failure_code. Sends nothing, reads no key, never reads `contentBlocks`.
