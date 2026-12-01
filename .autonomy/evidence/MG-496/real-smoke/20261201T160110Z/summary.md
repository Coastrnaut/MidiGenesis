# MG-181 real provider smoke

- Timestamp (UTC): 2026-12-01T16:01:10Z
- Source revision: f021e8c71a452785142442b34bcb481595945831
- Brief (fixed, original): "uplifting orchestral cue in C major, 90 seconds" (id uplifting-orchestral-c-major, seed 181001)
- Parsed constraints: genre=classical; key=C major; duration_s=90; mood=uplifting
- Stored: no prompt text beyond the brief, no reasoning text, no key, no e-mail; key-material scan: clean

## Claude

- Endpoint: https://api.anthropic.com (network mode remote), account: account 1
- Key type (owner, 2026-11-30): "the keys are compared, they are the same"
- Request approval (owner, 2026-11-30): "approved, use opus 5.5"
- Scope: first key-file account, Claude Opus 5.5, one plan request plus at most one repair turn, 2048 output tokens per turn, one model listing; nothing else to the Claude API host
- Model listing: ok, 275 ms, request id `req_011ChbHX7dVvYZjAC99iLgDu`, ids: `claude-fable-5-2`, `claude-haiku-5-5`, `claude-sonnet-5-5`, `claude-opus-5-5`, `claude-fable-5-1`, `claude-opus-5`, `claude-sonnet-5`, `claude-fable-5`, `claude-opus-4-8`, `claude-opus-4-7`, `claude-sonnet-4-6`, `claude-opus-4-6`, `claude-opus-4-5-20251101`, `claude-haiku-4-5-20251001`
- Model used (verbatim from the listing): `claude-opus-5-5`
- Limits: max output tokens 2048, effort low, timeout 300000 ms
- Status: completed
- Requests sent: 1 listing, 2 plan request(s)
- Outcome: accepted, output validated: yes
- Cost: price not configured
- Audit: `claude-audit.mgaudit` sha256 `b2d253d700709a83e3ddd0c79202b0c05c504419481bcd4519bc1c37e4d2fc36`, 2 record(s), no transcript; offline replay of the recorded answers reproduced the MIDI byte-for-byte

| # | ms | Response model | Request id | Stop | Input | Output | Cache write | Cache read | Reasoning | Failure | Cost |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 5695 | `claude-opus-5-5` | `req_011ChbHX8fm59whX5jmudNH1` | end_turn | 2729 | 458 | 0 | 0 | not reported | - | price not configured |
| 2 | 4146 | `claude-opus-5-5` | `req_011ChbHXZ7RnYktCTreyUCW1` | end_turn | 3258 | 394 | 0 | 0 | not reported | - | price not configured |

## Local model

- Not run (skipped)

## Conformance (no quality claim)

| Arm | Tempo | Key | Meter | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence | MIDI SHA-256 |
|---|---|---|---|---|---|---|---|---|---|---|
| claude | 96.0 | C major | 4/4 | 36 | 90.0 | 7 | 1375 | 0.80 | 0.91 | `73e0feb142884d31` |
| local (not validated) | not run | | | | | | | | | |
| baseline (algorithmic) | 96.0 | C major | 4/4 | 36 | 90.0 | 4 | 550 | 1.00 | 0.87 | `0806e8afe0cadb71` |

Prompt adherence is MG-084 against the constraints compiled from the brief; structure adherence is MG-271 against each arm's own plan. Both are conformance metrics, not judgements of musical quality.
