# Data model: MG-4822

- **call_limit** (in the result of `studio role run`; not in a dry run): `ok`, `limit`, `at_provider`, `counted`, `reserved`, `reasons` (codes of MG-1363's
  [contract](../1363-mg-1363-privacy-provider-provider-request-send-preview-paylo-7/contracts/ceiling-verdict.md); empty when `ok`).
- **ProviderChainOptions::holdNextAfterRateLimit**: false by default; true for the studio's connections.
- **Wait before sending**: the milliseconds that the request now being asked is still held back on this computer; 0 when it is not held or has left. Not stored.
- **Pause before the next request**: the milliseconds that a request sent now would be held back; 0 when it would leave or be refused at once. Not stored.
- **Refusal** `budget.rate_limit_wait`: kind limit-exceeded, no HTTP status, not sent; `retryAfterMs` holds the remaining wait.
