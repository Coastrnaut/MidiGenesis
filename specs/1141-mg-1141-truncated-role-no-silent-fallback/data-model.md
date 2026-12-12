# Data model: MG-1141

## Provenance (in-memory additions)
- truncatedResponses: int >= 0; stopReasonRaw: string (last response; "" if none); fallbackCode: one of the codes
  below or "". Serialized by provenanceToJson only when non-zero/non-empty (`truncated_responses`,
  `stop_reason_raw`, `fallback_code`).

## RoleOutcome (one per provenance per step, run order)
| field | type | rule |
|---|---|---|
| role, stage | string | |
| source | model / mock / offline | |
| calls | int | provenance calls |
| tool_loop | bool | |
| truncated | bool | truncated_responses > 0 |
| truncated_responses | int | |
| stop_reason_raw | string | |
| fallback | bool | source offline and (calls > 0 or reason non-empty) |
| fallback_reason_code | string | "" unless fallback; provenance code, else `invalid_answer` |
| fallback_reason | string | provenance fallback reason |

## Codes
`truncated`, `context_exhausted`, `refusal`, `invalid_answer`, `provider_failure`, `budget`, `cancelled`, `policy`.

## Session log event `fallback`
role, stage, message: `<code>: <reason>; stop_reason <raw>`.
