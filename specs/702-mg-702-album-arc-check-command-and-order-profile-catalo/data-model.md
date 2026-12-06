# Data model: MG-702

## Arc report (`result` of `studio album arc`)

| Field | Type | Notes |
|---|---|---|
| outcome | `scored` \| `no_profile_chosen` | verdict field of the envelope result |
| album | object | album revision (token, title, tracks) as in `studio album check` |
| order | string[] | track ids in the album order that was scored |
| tracks | [{id, measured}] | measured = song version present; else planned readings |
| album_order_profile | string, optional | the album's stored profile, informational only |
| arc | object | scored: profile, rule, observed_score, orders, method, seed, distribution, percentile (null when orders = 0), best_score, worst_score, statement; not scored: statement `no profile chosen` |
| note | string | `guards and descriptors, not quality judgements` |

Validation: distribution counts sum to `orders`; `method` is `exhaustive` iff tracks <= 8.

## Freeze record (`order-profiles.frozen.json`)

| Field | Notes |
|---|---|
| schema | `midigenesis.r6.order_profiles_frozen.v1` |
| feature | `MG-702` |
| contract | catalogue path |
| sha256 | catalogue sha256 at freeze |
| recorded_utc | ISO-8601 UTC |
| guarded_experiments | `["E31", "E32"]` |
| deviations | list of {date, reason, old, new, experiment_reference} |
