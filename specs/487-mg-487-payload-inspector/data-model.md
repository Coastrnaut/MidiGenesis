# Data model: MG-487

| Entity | Fields | Rules |
|---|---|---|
| PayloadPreview | destination, url, leavesComputer, provider, model, decision, headers (credential values `[REDACTED]`), body, bodySha256 (64 lowercase hex), streaming, report, retention | Built without I/O and without reading credentials. |
| PayloadApproval | armed digest, armed url | `approve` refuses when the policy refuses or the body is empty. `consume` returns `payload.not_approved` when not armed and `payload.mismatch` when the digest or URL differ (it also disarms). A match disarms and allows exactly one transmission. |
| ChainRecord (extended) | payloadBound: bool | True when the chain was built with an approval object. |
| StudioProviderPrefs (extended) | inspectPayload: bool | Persisted; default false. |

State machine (approval): idle → (approve) armed → (consume, match) idle and sent; armed → (consume, mismatch) idle and refused; idle → (consume) refused.
