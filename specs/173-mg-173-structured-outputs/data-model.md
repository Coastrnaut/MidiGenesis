# Data model: MG-173 Structured outputs

## SchemaViolation
`path` (JSON pointer-like, e.g. `/sections/0/bars`), `message`.

## ProviderSchemaReport
`ok`, `problems` (list of `path: reason`), `optionalParameters`, `unionParameters`.

## StructuredOptions
`maxAttempts` (1..4, default 2), `maxReplyBytes` (default 262144), `maxDepth` (default 32),
`maxNodes` (default 100000), `repairExcerptChars` (2000).

## StructuredResult
`ok`, `value` (Json), `attempts`, `constrained` (provider applied the schema), `failures` (reason per
attempt), `failure` (ProviderFailure: kind + code `structured.schema_unsupported` | `structured.no_json` |
`structured.too_large` | `structured.schema` | `structured.semantic` | `structured.truncated` |
`structured.incomplete` | provider codes), `last` (last StructuredResponse; usage, stop reason).

## State transitions
send -> provider failure | refusal | truncated | incomplete -> FAIL (no repair)
send -> parse fail | schema fail | semantic fail -> (attempts < max) repair -> send ; else FAIL
send -> parse ok, schema ok, semantic ok -> OK
