# Data model: MG-677

## LocalModelDeclaration (run level, not serialised at audit level)
| Field | Meaning | Empty means |
|---|---|---|
| runtime | serving runtime, e.g. `llama.cpp`, `mlx` | undeclared -> `unknown` |
| weightFormat | weight file format, e.g. `gguf`, `safetensors` | undeclared -> `unknown` |
| quantisation | e.g. `Q4_K_M`, `8bit` | undeclared -> `unknown` |

## AuditRecord additions (JSON names)
| JSON | Values | Rule |
|---|---|---|
| provider_class | mock, replay, local, cloud, offline | replay: mock and provider name starts `replay:`; mock: other mocks; local: local-compatible not remote; cloud: claude or remote local-compatible; offline |
| runtime | declared (redacted, <= 64 chars), `unknown`, `not_applicable` | declared only for `local`; non-local -> `not_applicable` |
| weight_format | same | same |
| quantisation | same | same |

Older audits: fields absent -> telemetry `unknown`, class derived from provider_kind/mock/provider.

## Export call line
`line` = `call`, `seq`, `provider`, `class`, `model`, `runtime`, `weight_format`, `quantisation`, `stop_reason`,
`stop_reason_raw`, `failure_code`, `failure_kind`, `tokens` {input, output, cache_creation, cache_read, reasoning,
reported}, `usd` (number|null), `millis` (int|null), `tool_count`.

## Export summary line
`line` = `summary`, `configuration` {provider, class, model, runtime, weight_format, quantisation}, `calls`,
`failures`, `tokens` {input, output, cache_creation, cache_read, reasoning, unreported_calls}, `usd` (number|null),
`usd_unknown_calls`, `millis_total`, `millis_known_calls`, `stop_reasons` {name: count}.
