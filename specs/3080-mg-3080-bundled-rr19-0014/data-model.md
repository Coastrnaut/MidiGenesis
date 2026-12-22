# Data model: MG-3080

## CallCostCell
| field | type | rule |
|---|---|---|
| seq | integer | the audit record's seq |
| basis | "known" / "upper_bound" / "unbounded" | known: cost known; upper_bound: unknown with a ceiling; unbounded: unknown, no ceiling |
| usd | number or null | the cost when known, else null |
| usd_upper_bound | number or null | equals usd when known; the ceiling when upper_bound; null when unbounded |

## AuditCostReview (`result.cost`)
| field | type | rule |
|---|---|---|
| usd_known | number | sum of known cells' usd |
| calls_known / calls_upper_bound / calls_unbounded | integer | counts per basis |
| usd_upper_bound | number or null | usd_known + sum of ceilings used; null when calls_unbounded > 0 |
| ceilings_used / ceilings_unused | integer | a ceiling on a known call is unused |
| approvals | integer 0 or 1 | accepted score recorded |
| usd_per_approval | number or null | usd_known / approvals when approvals > 0 and every call known |
| usd_per_approval_reason | string | "" when a number; "no approvals"; "cost unknown" |
| usd_per_approval_upper_bound | number or null | usd_upper_bound / approvals when both exist |
| calls | array of CallCostCell | sorted by seq |

No field names a saving.

## Validation of `reservations`
Each entry an object with integer `seq` present in the audit and number `usd_ceiling` >= 0; a seq at most once. Any
violation: `studio.usage.reservations`, exit 2, nothing written.
