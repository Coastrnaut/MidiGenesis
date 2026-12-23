# Data Model: MG-4237

## KeyRecheckRule

| Value | Name in records and on the command line | Meaning |
|-------|------------------------------------------|---------|
| EstimateV1 | `estimate_v1` / `estimate-v1` | default; today's rule: the key field breaks when the estimate leaves the asked key |
| ScaleShareV2 | `scale_share_v2` / `scale-share-v2` | named by the studio window and new callers; FR-002 keeps the field when declared key and scale share hold |

A record without `key_check` means `estimate_v1`. The hint of FR-012 is never serialised.

## BriefFieldStatus.status (key field)

`kept | broken | unsatisfied_before | fixed | not_stated` as today, plus `kept_estimate_flipped` (FR-003). Transitions for the
key field under `scale_share_v2`:

| Before met | After met | Declared key held or asked | Share after >= before | Status |
|------------|-----------|----------------------------|-----------------------|--------|
| yes | yes | any | any | kept |
| yes | no | yes | yes | kept_estimate_flipped (warning) |
| yes | no | no | any | broken |
| yes | no | any | no | broken |
| no | any | any | any | as today (fixed / unsatisfied_before) |

When the estimate leaves the asked key: a song without a declared key before or after, or an unknown asked scale, gives
`broken` (the v1 result). No pitched note before
or after, or all twelve pitch classes equally long: `not_stated` (the v1 result, no key detail).

## KeyCheck (the key detail)

| Field | Type | Meaning |
|-------|------|---------|
| rule | string | `scale_share_v2` |
| asked | string | the asked key text ("C major") |
| estimate_before, estimate_after | string | the estimate's text ("A minor", "D undecided", tied keys as "tie") |
| margin_before, margin_after | number or null | the estimate's lead over the second key |
| scale_share_before, scale_share_after | number or null | FR-002 share, 6 decimals; null when not measurable |
| declared_before, declared_after | string | the declared key text, or "not declared" |
| outcome | string | `warning` or `rejected` |
| reason | string | which condition decided: `declared_key_and_share_held`, `share_lowered`, `declared_key_changed`, `key_not_declared`, `share_not_measurable` |

## LoopStep (recheck kind)

Two optional fields: `warning` (string) and `key_check` (KeyCheck), written only when set.

## RecheckResult JSON

Optional `warnings` (array of strings) and `key_check` (KeyCheck), written only when set.
