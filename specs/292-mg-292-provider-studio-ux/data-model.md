# Data model: MG-292

## StudioProviderPrefs (settings group `studio/`, version 1)
| Field | Type | Default | Validation |
|---|---|---|---|
| version | int | 1 | future version -> defaults |
| mockMode | bool | false | |
| priceModel | string | "" | validateModelId when set |
| inputPerMTok / outputPerMTok | optional double | unset (unknown) | finite, 0..1e6 |
| currency | string | "USD" | 1..8 chars [A-Z] |
| budgetMaxRequests | int | 0 (unlimited) | 0..10000 |
| budgetMaxTotalTokens | int64 | 0 | 0..1e9 |
| budgetMaxCost | double | 0 | finite, 0..1e6 |
| transcriptRetentionDays | int | 0 (off) | 0..365 |
| shareTitle / shareTrackNames | bool | false | |

Never stored: keys, tokens, prompts, e-mail addresses (account selection stays in provider settings as before).

## StudioMode
Offline | Mock | Local | Claude. Claude provider choice -> Claude; LocalCompatible -> Local; Offline + mockMode -> Mock; else Offline.

## ActionOutcome
Done | Failed | ConsentDeclined | Gated | Mock. Status record: outcome, text, local time, mock flag.

## TransportCounters
attempts, hostLookups, networkObjects (uint64, monotonic, process-wide).
