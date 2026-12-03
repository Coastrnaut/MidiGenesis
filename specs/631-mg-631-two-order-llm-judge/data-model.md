# Data model: MG-631 Two-order LLM judge

## JudgeSet (`mg.judge.set/1`, fixture file)
| Field | Type | Rules |
|---|---|---|
| schema | string | `mg.judge.set/1` |
| name | string | 1..64 bytes |
| synthetic | bool | must be present; fixture sets are `true` |
| pairs | array of JudgePair | 1..500 |

JudgePair: `id` ([A-Za-z0-9_.-]{1,64}, unique), `brief` (1..300 bytes), `a`, `b` (JudgeCandidate). JudgeCandidate:
`id` (1..64 bytes, a.id != b.id), `facts` (1..8192 bytes). Errors: `orch.judge.set.parse`, `.schema`, `.empty`,
`.too_many`, `.field`, `.duplicate_pair`, `.same_candidate`.

## JudgeOrder
`a_first` (A shown first) | `b_first`.

## JudgeLabels
`first`, `second`: shown labels, `[C-Z][1-9]`, first != second; labels of `b_first` differ from those of `a_first`.

## OrderVerdict
| Field | Notes |
|---|---|
| order, labels | as asked |
| pick | `a` / `b` / `tie` / `invalid` (mapped back to candidates) |
| pickedFirstShown | true when the pick is the candidate shown first |
| confidence | low / medium / high ("" when invalid) |
| decisiveFact | <= 120 bytes |
| invalidCode | `orch.judge.reply.empty`, `.too_large`, `.not_json`, `.schema`, `.verdict`, `.confidence`, `.evidence`, `.decisive_fact` |
| replyHash | SHA-256 of the raw reply (reply itself not stored) |

Size limits: a reply over 16 KiB (16384 bytes) is invalid (`orch.judge.reply.too_large`) and is not parsed; evidence
items are 1..120 bytes (1..5 per label) and the decisive fact at most 120 bytes. Oversize facts (over 8192 bytes per
candidate) or briefs (over 300 bytes) refuse the whole set at load time (`orch.judge.set.field`), before any request.

## PairDecision
| Field | Notes |
|---|---|
| pair | pair id |
| outcome | `winner_a`, `winner_b`, `tie`, `escalate`, `provider_failed`, `uncertain`, `abandoned` |
| consistent | both valid and same pick |
| flipped | both valid and picks differ |
| invalid | at least one reply invalid |
| verdicts | 0..2 OrderVerdict (in order asked) |
| escalateTo | target name when `escalate` |
| provider, providerKind, model, mock | label of the judge |
| failureKind, failureCode | when `provider_failed` |

Decision table: (a,a)->winner_a; (b,b)->winner_b; (tie,tie)->tie; any other valid combination -> flip, tie or
escalate; any invalid -> invalid, tie or escalate (not a flip).

## FlipStats (row of `mg.judge.flip/1`)
provider, mock, pairs, valid, consistent, flips, ties, escalations, winners, invalid, provider_failed, uncertain,
decisive_verdicts, first_position_wins, flip_rate (null when valid == 0), first_position_rate (null when no decisive
verdict), usable (flip_rate known and <= threshold).

## RecordedVerdict (`mg.judge.verdicts/1`, JSON lines)
`schema`, `provider`, `mock` (bool, required), `pair`, `order`, `labels` [first, second], `reply` (<= 16 KiB). Errors
`orch.judge.verdicts.*` with line number. Missing order for a pair -> decision `uncertain`.

## Judge events (workspace event log, schema `mg.judge.event/1`)
- `judge.pair.request`: attempt, pair, order, labels, requestDigest, provider, providerKind, model, mock.
- `judge.pair.result`: attempt, PairDecision JSON, usage (input/output tokens, reported flag).
State: attempt with requests and no result = uncertain (never resent; `run` refuses `orch.judge.uncertain` for the
pair until the person abandons it, which records a result with outcome `abandoned`).
