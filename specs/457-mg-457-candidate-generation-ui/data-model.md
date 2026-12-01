# Data model: MG-457 Candidate generation UI

All records are workspace events (subject = the task id, payload compact JSON <= 16 KiB). No schema change.

## variant.job (schema mg.variant.job/1)

| Field | Type | Rule |
|---|---|---|
| schema | string | "mg.variant.job/1" |
| task | string | task id |
| count | int | 1..8 |
| baseSeed | int | 0..2^53-1 |
| seeds | int[] | baseSeed + i, i = 0..count-1 |
| tracks | string[] | 1..8 names, existing, unlocked, inside the task scope tracks (empty scope = any track) |
| engine | string | "native" or a provider engine label (1..32, [a-z0-9_.:-]) |
| providerProfile | string | "offline" (native) or a valid MG-483 profile id |
| model | string | label <= 128 bytes |
| mock | bool | carried into candidate provenance |
| tokensPerVariant | int | 0..10^9, worst-case tokens of one provider variant (0 for native) |
| limits | object | {maxRequests 0..10000, maxTokens 0..10^12 (0 = no limit), maxSeconds 0..604800 (0 = no limit)} |
| actor | string | "user" |

The job id is the id of this event.

## variant.start (mg.variant.start/1)

`{schema, job, index, seed}` written before the variant runs.

## variant.result (mg.variant.result/1)

| Field | Rule |
|---|---|
| job, index, seed | as above |
| outcome | stored / refused / failed / not_run |
| candidate | MG-363 record hash (stored only) |
| created | false when an identical candidate already existed |
| sameAs | earlier index with the same candidate record hash, or absent |
| code | refusal (ingest.*), failure (error code) or not-run reason (limit.requests, limit.tokens, limit.time, cancelled) |
| requests | provider requests the variant used (0 for native) |
| tokens | reported tokens or null (unknown) |
| countedTokens | tokens counted against the limit (reported, else tokensPerVariant) |
| elapsedMs | wall time of the variant |

## Derived view

- Row state per index: no start and no result = not_run_yet; start without result = interrupted; else the outcome.
- Job state: requested (no start yet), interrupted (some row not_run_yet/interrupted after a start), complete (every
  row has a result and none is a limit or cancel stop), stopped (a not_run result exists).
- Usage: sums of requests, countedTokens, elapsedMs; number of variants with unknown tokens.
