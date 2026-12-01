# MG-181 real provider smoke

- Timestamp (UTC): 2026-12-01T16:00:07Z
- Source revision: f021e8c71a452785142442b34bcb481595945831
- Brief (fixed, original): "uplifting orchestral cue in C major, 90 seconds" (id uplifting-orchestral-c-major, seed 181001)
- Parsed constraints: genre=classical; key=C major; duration_s=90; mood=uplifting
- Stored: no prompt text beyond the brief, no reasoning text, no key, no e-mail; key-material scan: clean

## Claude

- Endpoint: https://api.anthropic.com (network mode remote), account: account 1
- Key type (owner, 2026-11-30): "the keys are compared, they are the same"
- Request approval (owner, 2026-11-30): "approved, use opus 5.5"
- Scope: first key-file account, Claude Opus 5.5, one plan request plus at most one repair turn, 2048 output tokens per turn, one model listing; nothing else to the Claude API host
- Model listing: failed: [network] net.unreachable: offline or unreachable: TLS initialization failed
- Model used (verbatim from the listing): ``
- Limits: max output tokens 2048, effort low, timeout 300000 ms
- Status: blocked (model listing failed: [network] net.unreachable: offline or unreachable: TLS initialization failed)
- Requests sent: 1 listing, 0 plan request(s)
- Outcome: not-run, output validated: no
- Cost: 
- Audit: not written

## Local model

- Endpoint: http://127.0.0.1:1234/v1 (network mode local), account: none (loopback)
- Local model (owner, 2026-11-30): "the owner chose to run MG-128 with their local model"
- Model qwen/qwen3.8-27b in LM Studio, loopback only
- License: apache-2.0 (official Hugging Face model card Qwen/Qwen3.8-27B, as stated by the owner)
- Model listing: ok, 102 ms, request id `-`, ids: `qwen/qwen3.8-27b`, `text-embedding-nomic-embed-text-v1.5`
- Model used (verbatim from the listing): `qwen/qwen3.8-27b`
- Limits: max output tokens 4096, timeout 900000 ms
- Status: completed
- Requests sent: 1 listing, 1 plan request(s)
- Outcome: accepted, output validated: yes
- Cost: price not configured
- Audit: `local-audit.mgaudit` sha256 `b4f6af461947a16797b6e4637bf40917e8001f12599977048ec5f53d366090be`, 1 record(s), no transcript; offline replay of the recorded answers reproduced the MIDI byte-for-byte

| # | ms | Response model | Request id | Stop | Input | Output | Cache write | Cache read | Reasoning | Failure | Cost |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 29663 | `qwen/qwen3.8-27b` | `chatcmpl-ncwea8hk28scx69bqmsl9` | stop | 695 | 1865 | 0 | 0 | 1283 | - | price not configured |

## Conformance (no quality claim)

| Arm | Tempo | Key | Meter | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence | MIDI SHA-256 |
|---|---|---|---|---|---|---|---|---|---|---|
| claude (not validated) | not run | | | | | | | | | |
| local | 120.0 | C major | 4/4 | 45 | 90.0 | 10 | 3460 | 0.80 | 0.95 | `63a11dbc6cca45a7` |
| baseline (algorithmic) | 96.0 | C major | 4/4 | 36 | 90.0 | 4 | 550 | 1.00 | 0.87 | `0806e8afe0cadb71` |

Prompt adherence is MG-084 against the constraints compiled from the brief; structure adherence is MG-271 against each arm's own plan. Both are conformance metrics, not judgements of musical quality.
