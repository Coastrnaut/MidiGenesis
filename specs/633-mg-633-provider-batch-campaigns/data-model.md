# Data model: MG-633 Provider batch campaigns

All events: kind `campaign.*`, subject = the song workspace id, payload JSON with `"schema":"mg.campaign/1"` and
`"campaign":<campaign id>` (the id of the `campaign.created` event). Payload <= 16 KiB. Blobs kind `brief`.

## Campaign (`campaign.created`)

| Field | Rule |
|---|---|
| label | `[a-z0-9-]{1,40}` |
| budget | `campaign:<label>` (MG-485 session budget, created here; refused if it exists) |
| limits / claudeLimits / qwenLimits | BudgetLimitValues (session, role `claude`, role `qwen`) |
| stages[] | key `[A-Za-z0-9._-]{1,16}` unique, title <= 64, lane `claude|qwen|offline`, maxOutputTokens 1..32768, repairTurns 0..1; 1..32 stages |
| briefs[] | id `[a-z0-9_-]{1,32}` unique, text 1..16384 bytes stored as blob, hash in payload; 1..64 briefs |

## Step

A step is (brief, stage, turn); turn 1 = first ask, 2 = repair. Keys `brief/stage/turn`.

### `campaign.step.request` (write-ahead, after the reservation)
request (= this event id), brief, stage, turn, lane, providerAttempt, requestDigest (SHA-256 hex), provider, providerKind,
model, mock, retryOf (request id, optional).

### `campaign.step.released`
request, providerAttempt, reason (`never_dispatched`). Ledger attempt settled failed_unsent (no charge).

### `campaign.step.result`
brief, stage, turn, request ("" offline), status `accepted|refused|provider_failed|offline_done`, outputHash (blob),
reasons[] (<= 10 x 200 bytes), failureCode, inputTokens, outputTokens, usageReported.

### `campaign.step.decision`
brief, stage, turn, decision `advance|repair|brief_failed|brief_held`.

### `campaign.step.resolved`
request, choice `retry|abandon`, actor (`user`), acknowledged (bool).

## Step state (folded)

| Condition | State |
|---|---|
| decision present | decided |
| result, no decision | stored (finished on resume, no send) |
| request, ledger attempt reserved and not dispatched, no result | never_sent (released + resent on resume) |
| request, attempt dispatched / uncertain / settled, no result, not resolved | uncertain (held) |
| uncertain + resolved retry | new request (retryOf) on next run |
| uncertain or provider_failed + resolved abandon | brief abandoned |
| provider_failed result (decision brief_held), not resolved | held |

## Brief state
`pending` -> `running` -> `done` | `failed` (guard failed after repair) | `held` (uncertain or provider failure) | `abandoned`.

## Reservation entry (view)
providerAttempt, brief, stage, turn, lane, model, state (attemptStateName, `released` when failure code is
`campaign.released`), dispatched, reservedInputTokens, reservedOutputTokens, reservedCostMicros, charged (requests,
tokens, cost from `attemptCharge`).
