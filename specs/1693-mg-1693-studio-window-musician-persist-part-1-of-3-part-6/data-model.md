# Data Model: MG-1693

Call identity record (MG-1228) plus:

| Field | States | Rules |
|-------|--------|-------|
| `runtime.context_length` | `known` with `value` (decimal digits, > 0) and `source` `settings`; or `unavailable` with a non-empty `reason` | required in schema 2; a schema 1 line reads as unavailable "not recorded by schema 1" |

Reasons: cloud routes "cloud provider: weights and runtime are not reported"; local route without a value "the runtime
did not report a context length"; route without runtime identity "the runtime identity was not given for this route".
