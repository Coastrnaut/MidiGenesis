# MG-128 real local run: approvals, conditions and findings

## Owner approvals (given in chat on 2026-11-30, relayed by the lead)

- The owner chose to run MG-128 with their local model.
- Model `qwen/qwen3.8-27b`, loaded in LM Studio and served at `http://127.0.0.1:1234` (OpenAI-compatible).
- License: apache-2.0 on the official Hugging Face card `Qwen/Qwen3.8-27B` (verified by the lead).
- Only loopback (127.0.0.1) calls allowed: no remote host, no API keys, no Claude calls, no downloads.

## Conditions of this run

- Harness: `tests/tools/hybrid_run.cpp` at revision `b3ae46124ed7995831aba97b21db3aeef22e19c9`, Release build,
  Windows 11 x64 reference host.
- Pre-check: `curl -s http://127.0.0.1:1234/v1/models` listed `qwen/qwen3.8-27b` and
  `text-embedding-nomic-embed-text-v1.5`; the harness's own listing (`GET /v1/models` through the guarded
  transport) returned the same two ids, and only `qwen/qwen3.8-27b` as a chat model.
- Network mode local-only; loopback endpoint, so no consent and no token (capabilities: consent not required).
- Settings via the MG-172/178 path (saved and reloaded): max output tokens 4096, timeout 900 s,
  temperature 0.7, top_p 0.9, context length unknown (0). Structured plan: 2 attempts (1 repair turn).
- Reasoning text was never read or stored; only `reasoning_tokens` counts are recorded.

## Outcome

All three briefs completed end to end; for each, both attempts were answered by the real model
(`finish_reason` `stop`, response model `qwen/qwen3.8-27b`), both were schema-valid JSON and both were
rejected by the semantic check, so every brief fell back to the offline planner (FR-002 fallback with a real
model; FR-001 model identity and runtime recorded). No plan from the model was accepted.

| Brief | Attempt 1 engine id | Attempt 2 (repair) engine id |
|---|---|---|
| calm-piano-d-major | `catalog:gentle_piano` | `piano` |
| energetic-synthwave-128 | `synthwave_pulse_kick` | `drums` |
| melancholic-ambient-a-minor | `ambient_catalog_soft_pad_slow` | `pad` |

Because the fallback plan is the offline planner for the same brief and seed, the LLM arm and the baseline
have identical plan and MIDI hashes; the comparison therefore shows no difference, and says nothing about
musical quality either way.

## Finding (for the lead; not changed here)

`planSystemPrompt()` asks for `"engine": catalog strategy id` but never lists the valid ids, and
`planOutputSchema()` leaves `tracks[].engine` as a free string (no enum), so constrained decoding cannot
help. The repair turn returns the rejection message but still no list. The model therefore invented
plausible ids on every attempt. Listing the allowed engine ids per role in the prompt (or an enum in the
schema, within the MG-173 provider schema limits) is the likely fix; it would need its own feature work
and a rerun of this harness.
