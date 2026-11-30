# Data model: MG-178 Local Qwen / LM Studio

## LlmEndpointConfig (extended, trailing fields)

| Field | Default | Rule |
|---|---|---|
| baseUrl | "" | policy-checked (loopback / approved private profile / allowlisted HTTPS) |
| model | "" | must be non-empty at send (or request model); never defaulted |
| timeoutMs | 60000 (struct), 300000 (LM Studio preset) | 1 000..900 000 in `validateEndpointConfig`; > 900 000 refused at send |
| maxTokens | 2048 | > 0 |
| contextTokens | 0 | >= 0; when > 0, maxTokens < contextTokens; preflight: estimate + maxTokens <= contextTokens |
| supportsTools | true | false -> requests with tools refused as unsupported |
| supportsStructuredOutput | true | false -> requests with an output schema refused as unsupported |
| apiToken | empty | secret source read on demand; header `Authorization: Bearer` |
| resolver | empty (system) | DNS hook for MG-170 checks |

## LocalServerPreset

`name` ("LM Studio"), `baseUrl` ("http://127.0.0.1:1234/v1"), `timeoutMs` (300000), `notes`; no model.

## ModelListResult

`ok`, `models` (ids in server order, <= 500), `truncated`, `failure` (typed), `elapsedMs`.
