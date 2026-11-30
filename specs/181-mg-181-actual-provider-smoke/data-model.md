# Data model: MG-181 Actual provider smoke

## SmokeConfig
| Field | Default | Rule |
|---|---|---|
| keyFilePath | empty | required for the Claude section; read only through `mg::qt::loadKeyFile` |
| claudeBase | `https://api.anthropic.com` | HTTPS, host `api.anthropic.com`, port 443, no path/user info (tests may allow a loopback mock explicitly) |
| claudeModel | `claude-opus-5-5` | must be an approved id (FR-012) |
| claudeMaxOutputTokens | 2048 | must be 1..2048 |
| claudeEffort | `low` | low/medium/high/xhigh/max |
| localEndpoint / localModel | `http://127.0.0.1:1234/v1` / `qwen/qwen3.8-27b` | loopback only |
| runClaude / runLocal | true / true | |
| brief | fixed: `uplifting-orchestral-c-major`, "uplifting orchestral cue in C major, 90 seconds", seed 181001 | |

## ScopeGuard
Counts `listings` (max 1) and `planRequests` (max 2); `close()` makes every later take fail. State: open -> closed.

## SendRecord (per plan request)
index, wallMs, ok, responseModel, responseModelApproved, requestId, stopReasonRaw, stopReason, usageReported,
inputTokens, outputTokens, cacheCreationTokens, cacheReadTokens, reasoningTokens, failureKind, failureCode,
failureStatus, failure (redacted), contentSha256, contentBytes, payloadSha256, payloadBytes, redactions, cost.

## ProviderSection
provider, endpoint, networkMode, account ("account 1" / "loopback"), approval quotes, listing {ok, status,
requestId, ids, hasMore, elapsedMs, failure}, model, status (completed | blocked), blockedReason, sends, attempts,
repairNeeded, attemptFailures, outcome (accepted | fallback | cancelled | not-run), fallbackReason, arm
(mghybrid::ArmResult), requests {listings, planRequests}, budget summary, cost, audit {file, sha256, records,
replayReproduced, replayNote}.

## SmokeEvidence
formatVersion 1, feature "MG-181", timestampUtc, revision, brief id/text/seed, parsedConstraints, claude section,
local section, baseline arm, reasoningTextStored=false, keyMaterialScan ("clean" or the offending file names).
