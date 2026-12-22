# Data model: MG-2984

## AttemptResponseClass

| Field | Type | Rule |
|-------|------|------|
| class | text | answered, truncated, context_exhausted, refusal, empty, failed (FR-001 order) |
| served_model | text | response model, at most 128 bytes; `unreported` when empty |
| requested_model | text | as given by the caller, at most 128 bytes |
| runtime.kind | text | claude, local-compatible, mock, offline; `mock` whenever the response is a mock |
| runtime.mock | bool | isMock or kind mock |
| runtime.provider | text | provider name, at most 64 bytes |
| runtime.elapsed_ms | integer | caller's attempt time; -1 when unknown or negative |
| visible_bytes | integer | UTF-8 byte size of the visible text |
| tool_calls | integer | number of tool calls |
| stop_reason_raw | text | at most 64 bytes |
| failure_kind, failure_code | text | set only for `failed` (`none` when the kind is none); code at most 64 bytes |

Classification rules: failed when `ok` is false and the failure kind is not refusal or context exhausted; refusal when the stop
is refusal or the failure kind is refusal; context_exhausted when the stop is the context window or the failure kind is
context exhausted; truncated when the stop is the output limit; empty when no text and no tool calls; else answered.
