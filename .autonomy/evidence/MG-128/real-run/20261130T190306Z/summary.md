# MG-128 hybrid composition run

- Timestamp (UTC): 2026-11-30T19:03:06Z
- Source revision: a90a9d2ae9419514d54f9246ed51683eb8af1345
- Endpoint: http://127.0.0.1:1234/v1 (network mode local, consent required: no)
- Model (exactly as listed): `qwen/qwen3.8-27b` (listed: yes)
- Listing (GET /v1/models, 26 ms): `qwen/qwen3.8-27b`, `text-embedding-nomic-embed-text-v1.5`
- Settings: max output tokens 4096, timeout 900000 ms, temperature 0.70, top_p 0.90
- Status: completed
- Reasoning text stored: no (only reasoning token counts)

## Plan requests

| Brief | Outcome | Attempts | Request ms | Prompt tok | Completion tok | Reasoning tok | Finish | Plan SHA-256 | MIDI SHA-256 |
|---|---|---|---|---|---|---|---|---|---|
| calm-piano-d-major | accepted | 1 | 13093 | 682 | 825 | 529 | stop | `494e1ec789ff86bd` | `9adaa3d67cc8bed1` |
| energetic-synthwave-128 | accepted | 1 | 22840 | 694 | 1594 | 1028 | stop | `022962bdaec1db6a` | `116cd7fa86f2a85e` |
| melancholic-ambient-a-minor | accepted | 1 | 18545 | 690 | 1300 | 814 | stop | `d9403d523d38ec72` | `98e755b3c18f952a` |

## Metric conformance (LLM arm vs algorithmic baseline; no quality claim)

| Brief | Arm | Tempo | Key | Meter | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence | Compose ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| calm-piano-d-major | llm | 80.0 | D major | 4/4 | 40 | 120.0 | 1 | 266 | 1.00 | 0.81 | 2 |
| calm-piano-d-major | baseline | 128.0 | D major | 4/4 | 64 | 120.0 | 5 | 2070 | 1.00 | 1.00 | 3 |
| energetic-synthwave-128 | llm | 128.0 | A minor | 4/4 | 64 | 120.0 | 7 | 3773 | 1.00 | 0.95 | 6 |
| energetic-synthwave-128 | baseline | 128.0 | E minor | 4/4 | 104 | 195.0 | 6 | 5572 | 1.00 | 0.94 | 6 |
| melancholic-ambient-a-minor | llm | 66.0 | A minor | 4/4 | 44 | 160.0 | 7 | 1272 | 1.00 | 0.91 | 1 |
| melancholic-ambient-a-minor | baseline | 70.0 | A minor | 4/4 | 88 | 301.7 | 5 | 549 | 1.00 | 0.93 | 0 |

Prompt adherence is MG-084 against the constraints compiled from the brief; structure adherence is MG-271 against each arm's own plan. Both are conformance metrics, not judgements of musical quality.
