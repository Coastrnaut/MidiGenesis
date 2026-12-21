# Contract: caching, batch and uncached-equivalent counter (MG-1330)

**Claude body with caching on**: `"system":[{"type":"text","text":S,"cache_control":{"type":"ephemeral"}}]`; the last tool
gains `"cache_control":{"type":"ephemeral"}`. Off: unchanged.

**Order of the batch checks**: valid batch, opt-in, consent, limits (requests, input_tokens, output_tokens, total_tokens,
cost), allowance.

| Code | When | Route contacted |
|---|---|---|
| `batch.invalid` | 0 or more than 100 requests, bad or repeated name, mixed models, a request a normal send would refuse, or one that continues an answer with kept thinking | no |
| `batch.not_opted_in` | opt-in is off | no |
| `batch.consent_missing` | no recorded consent | no |
| `batch.over_cap` | a limit would be passed; the message names it | no |
| `batch.cap_unchecked` | a cost limit and an unknown cost | no |
| `batch.over_uncached_allowance` | the counter plus this batch passes the allowance | no |
| `batch.not_accepted` | the person did not accept this offer, or it was refused | no |
| `batch.offer_used` | this offer was already sent once | no |
| `batch.offer_changed` | the requests differ from the offer | no |
| `batch.privacy_refused` | the privacy filter refuses a request | no |
| `batch.not_saved` | the record cannot be saved | no |
| `batch.refused` | the provider refused the submission | yes, once |
| `batch.uncertain` | the outcome of the submission is unknown | yes, once |
| `batch.unknown` | collecting or cancelling a batch this sender does not hold | no |
| `batch.results_mismatch` | a result has an unknown or repeated name | yes, reading results |

**Provider window**: the cost text ends with "Counted as if nothing were cached: A CUR" and, with a cost limit, " of L CUR
allowed"; with uncounted requests, " (N requests not counted: no price)".

**Batch part of the provider window**: control "Offer the batch route for Claude work with several independent requests"; its
text always ends with "Batch sending is not available in this version yet; nothing was sent."

**Study usage file**: `cache_write_5m` and `cache_write_1h` per request. `mg_evidence token-bound` refuses a file without
them (`token_bound.missing_column`) and a row that lost one (`token_bound.partial_usage`, naming the row).
