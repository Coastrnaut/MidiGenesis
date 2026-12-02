# Research: MG-589 Local model auto-detect

Sources (read-only page reads, 2026-12-01): S1040 LM Studio "List Models" (REST v1), S1041 LM Studio "REST API v0".

## R1 Where is the loaded context length?
- **Decision**: REST v1 `GET /api/v1/models`: `models[]` with `type` (`llm` | `embedding` | `decision`), `key`,
  `display_name`, `loaded_instances[]` (empty when not loaded) each with `id` and `config.context_length` (the
  loaded context, distinct from `max_context_length`), and `capabilities.trained_for_tool_use` (S1040). Fallback:
  v0 `GET /api/v0/models`: `data[]` with `id`, `type` (`llm` | `vlm` | `embeddings` in the examples), `state`
  (`loaded` | `not-loaded`), `max_context_length` (S1041); `loaded_context_length` is read when present (reported by
  the owner's LM Studio for qwen/qwen3.8-27b = 66048, not shown on the v0 page).
- **Rationale**: v1 is the documented, recommended API since LM Studio 0.4.0 (S1040); v0 covers older builds.
- **Alternatives**: OpenAI-compatible `/v1/models` only (no loaded state, no context length: rejected as primary,
  kept as last fallback with "context unknown"); asking the user (the status quo, MG-178).

## R2 Which id is used for chat?
- **Decision**: the loaded instance `id` (v1), else `key`; v0/compatible: `id`.
- **Rationale**: the instance id is what the server answers to for a loaded model; for the owner's setup both are
  `qwen/qwen3.8-27b`.

## R3 Embedding exclusion
- **Decision**: excluded when the type contains "embed" (v1 `embedding`, v0 `embeddings`) or the id contains "embed"
  (the existing MG-178 rule); v1 `decision` models are not chat models either.

## R4 Probe policy
- **Decision**: loopback literal `127.0.0.1` only (no `localhost` lookup), ports {1234, configured loopback port},
  1500 ms per request, guarded transport in local-only mode (MG-139 refuses anything else before a socket exists),
  no redirects, 512 KiB cap.
- **Alternatives**: scanning a port range (rejected: noisy, slow and unexpected); `localhost` (rejected: name lookup).

## R5 Interim parameter derivation (until MG-588)
- **Decision**: see spec clarification 5; values labelled `interim` so the MG-588 deriver replaces them.

## Limitations
- No real LM Studio is contacted by tests or by this agent (host busy with overnight runs); field names come from the
  official documentation (S1040, S1041) and the owner-reported `loaded_context_length`.
