# Data model: MG-589 Local model auto-detect

All types live in `mg::qt` (`include/midigenesis/qt/local_detect.h`); none is persisted.

## ProbeTrigger
`PlainLaunch` | `AiAccepted` | `AiSettingsOpened`. Allowed: `AiSettingsOpened`, or `AiAccepted` when the acceptance
gate is set and returns true. `PlainLaunch` is never allowed.

## LocalModelFacts
| Field | Type | Rule |
|---|---|---|
| id | QString | chat id (v1 loaded instance id, else key); trimmed, at most 256 chars |
| displayName | QString | v1 `display_name`, else id |
| type | QString | raw server type (may be empty) |
| chat | bool | false for embedding / decision types or "embed" in id |
| loaded / loadedKnown | bool | v1: non-empty loaded_instances; v0: state == loaded; compatible: unknown |
| loadedContextTokens | int | 0 = unknown; values outside 1..kMaxLocalContextTokens read as 0 |
| maxContextTokens | int | 0 = unknown |
| toolUse | optional<bool> | v1 `capabilities.trained_for_tool_use` |
| baseUrl | QString | `http://127.0.0.1:<port>/v1` |
| source | ListSource | NativeV1 / NativeV0 / OpenAiCompatible |

## DerivedLocalParameters
contextTokens, maxOutputTokens, timeoutSeconds, supportsTools, supportsStructuredOutput, origin (`interim` or the
deriver's label). Invariant: passes `validateLimits` and `validateLocalModelSettings`.

## LocalModelOffer
label (`Use local model <displayName>`), model (LocalModelFacts), params.

## LocalDetectResult
state (DetectState), probed (URLs, no secrets), models, offer (optional), requests (count), elapsedMs, detail (short
redacted text).

## DetectState
`not_allowed`, `consent_required`, `cancelled`, `no_server`, `token_required`, `malformed`, `no_chat_model`, `several_models` (only an OpenAI-compatible list with more than one chat model: the person chooses), `found`.
