# Contract: Claude Messages adapter (MG-168)

```cpp
namespace mg::qt {
inline constexpr const char* kAnthropicApiVersion = "2026-10-21";
inline constexpr const char* kAnthropicApiBase = "https://api.anthropic.com";
using CredentialSource = std::function<std::optional<QString>()>;
struct ClaudeConfig { QString baseUrl = kAnthropicApiBase; QString model; QString apiVersion = kAnthropicApiVersion;
                      int timeoutMs = 120000; int maxTokens = 4096; NetworkSettings network; CredentialSource credential; };
class ClaudeMessagesProvider : public mg::ai::ModelProvider {
public:
    explicit ClaudeMessagesProvider(ClaudeConfig cfg);
    std::string name() const override;                  // "claude@<host>"
    bool isMock() const override { return false; }
    mg::ai::ProviderCapabilities capabilities() const override;  // claudeCapabilities(), maxOutputTokens = cfg.maxTokens
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest&) override;
    void cancel() override;
};
QByteArray buildMessagesBody(const mg::ai::StructuredRequest&, const QString& model);   // pure, testable
mg::ai::StructuredResponse parseMessagesResponse(const QByteArray& body);              // pure
mg::ai::ProviderFailure parseMessagesError(int status, const QByteArray& body, const QByteArray& retryAfter, const QByteArray& shouldRetry);
}
```

## Order of checks in `send`

1. `evaluateEndpoint(baseUrl + "/v1/messages")` (offline -> `offline`; other -> `policy_refused`).
2. model non-empty, else `invalid_request` (`claude.model_missing`).
3. `validateRequest` (MG-167).
4. credential present, else `credential_missing` (`claude.credential_missing`).
5. cancelled -> `cancelled`.
6. `guardedPostJson` with headers `anthropic-version`, `authorization: Bearer <key>`, `content-type: application/json`.
7. 3xx -> `policy_refused` `net.redirect`; >= 400 -> `parseMessagesError`; transport errors -> timeout/cancelled/network; too large -> malformed.
8. 200 -> `parseMessagesResponse`; refusal -> failure `refusal` (`claude.refusal`, category in message).

## Response mapping

| API | StructuredResponse |
|---|---|
| `type != "message"` or no `content` array | malformed_response |
| `content[].type == "text"` | appended to `text` in order |
| `content[].type == "tool_use"` (`id`, `name`, `input` object) | `toolCalls` (validated) |
| other block types | ignored |
| `stop_reason` | `stopReason` + `stopReasonRaw` |
| `usage.*` | `usage` (reported = usage object present) |
| `model` | `model` |
| header `request-id` / body `request_id` | `requestId` |

Failure messages never contain the key, the prompt or the request body.
