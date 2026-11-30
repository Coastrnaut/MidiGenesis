# Research: MG-178 Local Qwen / LM Studio

Official LM Studio documentation read on **2026-11-30** (register id S078 for the OpenAI
compatibility page; the other pages are the same documentation site). Living documents: re-verify at
MG-181.

| Page | URL | Facts relied on (as read 2026-11-30) |
|---|---|---|
| OpenAI compatibility endpoints | https://lmstudio.ai/docs/developer/openai-compat | Supported endpoints: `GET /v1/models`, `POST /v1/responses`, `POST /v1/chat/completions`, `POST /v1/embeddings`, `POST /v1/completions` (also `POST /v1/decisions` listed). Examples use `http://localhost:1234/v1` ("The following examples assume the server port is `1234`"). The page does not state a default port, a bind address or whether usage is returned. |
| Server settings | https://lmstudio.ai/docs/developer/core/server/settings | Settings: Port; "Serve on Local Network" ("Allow other devices on the same local network to access the API server"); "Require Authentication" (clients provide a valid API token via the `Authorization` header); "Enable CORS"; "Just in Time Model Loading" (load models at request time). Bind addresses are not stated. |
| Authentication | https://lmstudio.ai/docs/developer/core/authentication | "By default, LM Studio does not require authentication for API requests"; tokens are created under Manage Tokens and shown once; example header `Authorization: Bearer $LM_API_TOKEN`. The status code for a missing/invalid token is not stated. |
| Structured output | https://lmstudio.ai/docs/developer/openai-compat/structured-output | JSON schema provided in `response_format.json_schema` on `/v1/chat/completions`; result is a JSON string in `choices[0].message.content`; "Not all models are capable of structured output, particularly LLMs below 7B parameters"; GGUF uses llama.cpp grammar sampling, MLX uses Outlines. |
| Tool use | https://lmstudio.ai/docs/developer/openai-compat/tools | `tools` array with `type: "function"`; calls in `choices[0].message.tool_calls` with `function.arguments` as a JSON string; `finish_reason` `tool_calls`; models without native tool support get default prompt-based tool support; malformed calls are returned as plain `message.content`. |

## R1 Model discovery

- Decision: `GET <base>/models` through the guarded transport (method field added); parse the OpenAI
  list shape `data[].id`; keep server order; at most 500 ids; no preselection.
- Rationale: documented endpoint; JIT loading means a listed or configured model may load on demand.
- Alternatives: LM Studio's own REST API (not part of the OpenAI-compatible surface; rejected).

## R2 Authentication

- Decision: optional bearer token per endpoint from Credential Manager target
  `MidiGenesis/compatible-token/<host>:<port>`; 401 -> typed authentication failure (status code
  mapping from MG-177, since LM Studio does not document its status).

## R3 Large local models

- Decision: `contextTokens` (0 = unknown), output limit (`maxTokens`), timeout default 300 000 ms in the
  LM Studio preset, accepted range 1 000..900 000 ms, listing timeout min(timeout, 30 000 ms);
  `supportsTools` / `supportsStructuredOutput` flags (the docs warn that small models may not support
  structured output and that tool calls may come back as plain text).
- Rationale: lead requirement for a ~27B model with slow first tokens; bounded per constitution.

## R4 Address of the preset

- Decision: `http://127.0.0.1:1234/v1` (the documented example uses `localhost:1234`; the IP literal
  avoids a name lookup and is accepted by the loopback policy). Users change it freely.
