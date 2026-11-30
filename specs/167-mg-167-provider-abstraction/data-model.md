# Data Model: MG-167 Provider abstraction

All types are in namespace `mg::ai` (header `include/midigenesis/ai/provider.h`, Qt-free).

| Entity | Fields | Rules |
|---|---|---|
| ProviderKind | Offline, LocalCompatible, Claude, Mock | names: offline, local-compatible, claude, mock |
| ProviderCapabilities | kind, remote, toolUse, structuredOutput, streaming, systemPrompt, requiresCredential, requiresConsent, maxOutputTokens | offline: all false, 0 |
| ToolDefinition | name, description, inputSchema (Json object), strict (default true) | name 1..64 chars `[A-Za-z0-9_-]` |
| ChatTurn | role ("user"/"assistant"), text | role restricted; first turn must be user |
| StructuredRequest | model, system, turns, tools, outputSchema (optional Json object), maxTokens | turns non-empty; maxTokens > 0; tools require toolUse; outputSchema requires structuredOutput; system requires systemPrompt when non-empty; maxTokens <= capabilities.maxOutputTokens when > 0 |
| ToolCall | id, name, input (Json object) | id and name non-empty; ids unique; input object |
| StopReason | None, EndTurn, MaxTokens, StopSequence, ToolUse, PauseTurn, Refusal, ContextWindowExceeded, Unknown | raw value kept in response |
| TokenUsage | input, output, cacheCreation, cacheRead, reported | counts >= 0 |
| FailureKind | see research R2 | retryable set: rate_limited, overloaded, server_error, timeout, network |
| ProviderFailure | kind, code, message, httpStatus, retryable, retryAfterMs (-1 none) | message never contains prompts/keys |
| StructuredResponse | ok, text, toolCalls, stopReason, stopReasonRaw, usage, model, providerName, providerKind, isMock, requestId, failure | ok == (failure.kind == None) |

State: a provider is stateless per request except `cancel()` (sticky until reset by the caller,
matching the existing OpenAiCompatibleProvider semantics).
