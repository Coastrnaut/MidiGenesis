# MG-128 hybrid composition run

- Timestamp (UTC): 2026-11-30T18:07:34Z
- Source revision: b3ae46124ed7995831aba97b21db3aeef22e19c9
- Endpoint: http://127.0.0.1:1234/v1 (network mode local, consent required: no)
- Model (exactly as listed): `qwen/qwen3.8-27b` (listed: yes)
- Listing (GET /v1/models, 14 ms): `qwen/qwen3.8-27b`, `text-embedding-nomic-embed-text-v1.5`
- Settings: max output tokens 4096, timeout 900000 ms, temperature 0.70, top_p 0.90
- Status: completed
- Reasoning text stored: no (only reasoning token counts)

## Plan requests

| Brief | Outcome | Attempts | Request ms | Prompt tok | Completion tok | Reasoning tok | Finish | Plan SHA-256 | MIDI SHA-256 |
|---|---|---|---|---|---|---|---|---|---|
| calm-piano-d-major | fallback: provider plan rejected (structured.semantic); algorithmic fallback | 2 | 25567 | 915 | 1668 | 928 | stop/stop | `5113b54bec9e50ad` | `57eddb63d8993554` |
| energetic-synthwave-128 | fallback: provider plan rejected (structured.semantic); algorithmic fallback | 2 | 38828 | 1081 | 2787 | 1727 | stop/stop | `d743c8482a09e49b` | `76e9a1c564ed3c35` |
| melancholic-ambient-a-minor | fallback: provider plan rejected (structured.semantic); algorithmic fallback | 2 | 35065 | 1038 | 2465 | 1453 | stop/stop | `5274b0651a217aa9` | `bcc60afe8c368b7e` |

## Metric conformance (LLM arm vs algorithmic baseline; no quality claim)

| Brief | Arm | Tempo | Key | Meter | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence | Compose ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| calm-piano-d-major | llm (fallback) | 128.0 | D major | 4/4 | 64 | 120.0 | 5 | 2070 | 1.00 | 1.00 | 3 |
| calm-piano-d-major | baseline | 128.0 | D major | 4/4 | 64 | 120.0 | 5 | 2070 | 1.00 | 1.00 | 2 |
| energetic-synthwave-128 | llm (fallback) | 128.0 | E minor | 4/4 | 104 | 195.0 | 6 | 5572 | 1.00 | 0.94 | 9 |
| energetic-synthwave-128 | baseline | 128.0 | E minor | 4/4 | 104 | 195.0 | 6 | 5572 | 1.00 | 0.94 | 16 |
| melancholic-ambient-a-minor | llm (fallback) | 70.0 | A minor | 4/4 | 88 | 301.7 | 5 | 549 | 1.00 | 0.93 | 1 |
| melancholic-ambient-a-minor | baseline | 70.0 | A minor | 4/4 | 88 | 301.7 | 5 | 549 | 1.00 | 0.93 | 1 |

Prompt adherence is MG-084 against the constraints compiled from the brief; structure adherence is MG-271 against each arm's own plan. Both are conformance metrics, not judgements of musical quality.
