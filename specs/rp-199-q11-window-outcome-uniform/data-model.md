# Data model: RP-199

## Window record (inputs the oracle reads)

| Source | Fields |
|---|---|
| result.json (per window) | window id, required flag (from the sealed manifest), accepted answer id, accepted response sha256, provider profile, model, written window/role outcome |
| wire log (per request, deduplicated by request id) | request id, window id, success, response sha256, normalised stop reason, usage, flags `response.truncated`, `context.exhausted` |

## Window outcome values

`accepted`, `accepted_after_recovery` (pass); `missing_result`, `truncated`, `refused`, `offline_material`,
`contradiction`, `linkage_mismatch`, `not_attempted` (fail).

## Cause class (failing windows)

`model`, `instrument`, `ambiguous` (as RP-198); `not_attempted` windows inherit the class of the halting window.

## Fixture row (`q11-cases.md`)

id; kind (negative/positive); construction; expected window outcome; cause class; Q11 under A; under B: Q11 reported and the Q1/Q10
consequence.

## Variant record

State `open` -> `A` (F0 exit receipt for sub-check 11 PASS, its sha256, RT verdict) or `B` (receipt not PASS, its
sha256 or "absent"); H2 date (EST); exposure field; refusal conditions.
