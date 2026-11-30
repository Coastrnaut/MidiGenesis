# MG-181 real provider smoke

- Timestamp (UTC): 2026-11-30T19:51:50Z
- Source revision: a5b7f1a94e54a680d9039f6de621393a762fcf07
- Brief (fixed, original): "uplifting orchestral cue in C major, 90 seconds" (id uplifting-orchestral-c-major, seed 181001)
- Parsed constraints: genre=classical; key=C major; duration_s=90; mood=uplifting
- Stored: no prompt text beyond the brief, no reasoning text, no key, no e-mail; key-material scan: clean

## Claude

- Endpoint: https://api.anthropic.com (network mode remote), account: account 1
- Key type (owner, 2026-11-30): "the keys are compared, they are the same"
- Request approval (owner, 2026-11-30): "approved, use opus 5.5"
- Scope: first key-file account, Claude Opus 5.5, one plan request plus at most one repair turn, 2048 output tokens per turn, one model listing; nothing else to the Claude API host
- Model listing: ok, 262 ms, request id `req_011ChZhJSn7dseRg2ry73jNP`, ids: `claude-fable-5-2`, `claude-haiku-5-5`, `claude-sonnet-5-5`, `claude-opus-5-5`, `claude-fable-5-1`, `claude-opus-5`, `claude-sonnet-5`, `claude-fable-5`, `claude-opus-4-8`, `claude-opus-4-7`, `claude-sonnet-4-6`, `claude-opus-4-6`, `claude-opus-4-5-20251101`, `claude-haiku-4-5-20251001`
- Model used (verbatim from the listing): `claude-opus-5-5`
- Limits: max output tokens 2048, effort low, timeout 300000 ms
- Status: completed
- Requests sent: 1 listing, 2 plan request(s)
- Outcome: accepted, output validated: yes
- Cost: price not configured
- Audit: `claude-audit.mgaudit` sha256 `d52961051178e4484584e814b19a4e4c7d9287e40275587f4f4fa490e9c1af83`, 2 record(s), no transcript; offline replay of the recorded answers reproduced the MIDI byte-for-byte

| # | ms | Response model | Request id | Stop | Input | Output | Cache write | Cache read | Reasoning | Failure | Cost |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 7671 | `claude-opus-5-5` | `req_011ChZhJTpcx3acbwTRKWwpK` | end_turn | 2729 | 468 | 0 | 0 | 0 | - | price not configured |
| 2 | 3718 | `claude-opus-5-5` | `req_011ChZhK2mGSgdsLcfgmKzAN` | end_turn | 3268 | 391 | 0 | 0 | 0 | - | price not configured |

## Local model

- Endpoint: http://127.0.0.1:1234/v1 (network mode local), account: none (loopback)
- Local model (owner, 2026-11-30): "the owner chose to run MG-128 with their local model"
- Model qwen/qwen3.8-27b in LM Studio, loopback only
- License: apache-2.0 (official Hugging Face model card Qwen/Qwen3.8-27B, as stated by the owner)
- Model listing: ok, 13 ms, request id `-`, ids: `qwen/qwen3.8-27b`, `text-embedding-nomic-embed-text-v1.5`
- Model used (verbatim from the listing): `qwen/qwen3.8-27b`
- Limits: max output tokens 4096, timeout 900000 ms
- Status: completed
- Requests sent: 0 listing, 1 plan request(s)
- Outcome: accepted, output validated: yes
- Cost: price not configured
- Audit: `local-audit.mgaudit` sha256 `7ef78d8627a36becf12db6277f3f2d91c64793d304d7466d9a499be94a8ed286`, 1 record(s), no transcript; offline replay of the recorded answers reproduced the MIDI byte-for-byte

| # | ms | Response model | Request id | Stop | Input | Output | Cache write | Cache read | Reasoning | Failure | Cost |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 24575 | `qwen/qwen3.8-27b` | `chatcmpl-vvdb7eynw5jtg7gtwqz6bi` | stop | 695 | 1837 | 0 | 0 | 1250 | - | price not configured |

## Conformance (no quality claim)

| Arm | Tempo | Key | Meter | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence | MIDI SHA-256 |
|---|---|---|---|---|---|---|---|---|---|---|
| claude | 96.0 | C major | 4/4 | 36 | 90.0 | 7 | 1553 | 0.80 | 0.94 | `0ba06193ac867b94` |
| local | 120.0 | C major | 4/4 | 45 | 90.0 | 9 | 2498 | 0.80 | 0.97 | `20fab4ef7eb42db3` |
| baseline (algorithmic) | 96.0 | C major | 4/4 | 36 | 90.0 | 4 | 550 | 1.00 | 0.87 | `0806e8afe0cadb71` |

Prompt adherence is MG-084 against the constraints compiled from the brief; structure adherence is MG-271 against each arm's own plan. Both are conformance metrics, not judgements of musical quality.
