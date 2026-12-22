# Data Model: MG-2922

Input: session roles (empty = default session), role outcomes (role, source, fallback, fallbackReasonCode).

Recovery view (JSON object, all keys always present):

| Key | Type | Rule |
|---|---|---|
| complete | bool | every requested role has an outcome |
| optional_skipped | array of role ids | runnable, not requested, no outcome; run order |
| damaged | object {role, code} or null | first outcome in run order with fallback; code = fallbackReasonCode or "fallback" |
| damaged_count | int | roles with at least one fallback outcome |
| never_attempted | array | requested roles after the damaged role in run order with no outcome (empty without damage) |
| recover | array | damaged role (if any), then every requested role without an outcome, run order, no duplicates |
| unknown_roles | array | outcome roles not in the run order, first-seen order |
