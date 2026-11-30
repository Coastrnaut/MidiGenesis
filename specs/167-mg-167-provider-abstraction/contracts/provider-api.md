# Contract: provider API (MG-167)

## Core (`midigenesis/ai/provider.h`, mg_core, no Qt)

```cpp
class ModelProvider {
public:
    virtual ~ModelProvider() = default;
    virtual std::string name() const = 0;
    virtual bool isMock() const = 0;
    virtual ProviderCapabilities capabilities() const = 0;
    virtual StructuredResponse send(const StructuredRequest& req) = 0;  // never throws
    virtual void cancel() {}
};
std::optional<ProviderFailure> validateRequest(const StructuredRequest&, const ProviderCapabilities&);
std::optional<ProviderFailure> validateToolCalls(const std::vector<ToolCall>&);
FailureKind failureKindForHttpStatus(int status);
bool isRetryable(FailureKind);
StopReason parseStopReason(std::string_view anthropicValue);   // unknown -> Unknown
StopReason stopReasonFromFinishReason(std::string_view openAi); // unknown -> Unknown
std::string failureKindName(FailureKind); std::string stopReasonName(StopReason); std::string providerKindName(ProviderKind);
ProviderFailure makeFailure(FailureKind, std::string code, std::string message, int httpStatus = 0, int retryAfterMs = -1);
std::string describeFailure(const ProviderFailure&);  // "[kind] code: message"

class OfflineProvider;            // capabilities: all false; send -> failure offline ("provider.offline")
class ScriptedModelProvider;      // isMock() == true; validates then returns scripted responses in order (last repeats)
ProviderCapabilities offlineCapabilities(), localCompatibleCapabilities(bool remote), claudeCapabilities();

class ModelPlanProvider : public PlanProvider;  // adapts ModelProvider to the MG-061 interface
StructuredResponse sendWithLocalFallback(ModelProvider& primary, ModelProvider* fallback, const StructuredRequest&);
Result<SongPlan> planWithModelFallback(ModelProvider*, const std::string& prompt, int maxAttempts, std::uint64_t seed, FallbackReport*);
```

Guarantees: `send` validates first (invalid/unsupported -> failure, no transport); `ok` iff no
failure; `isMock` copied from the provider; `sendWithLocalFallback` returns
`remote_fallback_refused` without calling either provider when `fallback->capabilities().remote`.

## Service layer (`midigenesis/qt/llm.h`, mg_qtsupport)

`OpenAiCompatibleProvider : PlanProvider, ModelProvider`
- `capabilities()`: kind LocalCompatible, remote = endpoint host is not loopback, toolUse,
  structuredOutput, systemPrompt true, streaming false, requiresCredential false, requiresConsent = remote,
  maxOutputTokens = config maxTokens.
- `send()`: MG-139 `evaluateEndpoint` first (offline -> `offline`, other refusal -> `policy_refused`,
  code = policy code); validation; cancel check; POST `<base>/chat/completions` with `model`,
  `messages`, `max_tokens`, `temperature`, `top_p`, `stream:false`, optional `tools`
  (`{type:"function",function:{name,description,parameters}}`) and `response_format`
  (`{type:"json_schema",json_schema:{name:"output",strict:true,schema}}`).
- Response mapping: 3xx -> policy_refused `net.redirect`; >= 400 -> `failureKindForHttpStatus`,
  `retry-after` seconds -> retryAfterMs; transport error -> network; deadline -> timeout; cancel ->
  cancelled; > 4 MiB or bad JSON or no choices -> malformed_response; `choices[0].message.content`,
  `tool_calls[].function.arguments` parsed as JSON objects; `finish_reason`; `usage`.
- `complete()`: unchanged signature; `error = describeFailure(failure)`.
