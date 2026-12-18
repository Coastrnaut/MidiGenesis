# Data model: MG-1293

`ai::TokenUsage` (in memory):

| Field | Meaning |
|-------|---------|
| outputTokens | output tokens (reasoning included) |
| reasoningTokens | reported reasoning tokens (meaningful only when reasoningReported) |
| reasoningReported (new) | true only when the provider gave a reasoning breakdown |
| reported | usage reported at all |

Cut-off failure (`ProviderFailure`): kind LimitExceeded, code `response.truncated`, httpStatus 200, message per
contracts/length-stop.md.
