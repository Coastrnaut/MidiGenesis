# Data Model: MG-168 Claude Messages API

| Entity | Fields | Rules |
|---|---|---|
| ClaudeConfig | baseUrl (default `https://api.anthropic.com`), model (required, no default), apiVersion (default `kAnthropicApiVersion` = `2026-10-21`), timeoutMs (default 120000), maxTokens (default 4096), network (NetworkSettings, default Offline), credential (CredentialSource) | empty model -> invalid_request; missing credential -> credential_missing; both before any connection |
| CredentialSource | `std::function<std::optional<QString>()>` | supplied by caller; empty/whitespace key counts as missing |
| GuardedHttpRequest | url, network, headers (name/value pairs), body, timeoutMs, maxResponseBytes (4 MiB) | url evaluated by MG-139 policy inside the transport |
| GuardedHttpResult | decision (PolicyDecision), status, body, responseHeaders (lower-case names), timedOut, cancelled, tooLarge, networkError (bool), errorString, elapsedMs | policy refusal => no network object created |

Response mapping to MG-167 `StructuredResponse` is specified in contracts/claude-adapter.md.
