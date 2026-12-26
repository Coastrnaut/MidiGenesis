# Data model: MG-4822

- **call_limit** (in the result of `studio role run`; not in a dry run): `ok`, `limit`, `at_provider`, `counted`, `reserved`, `reasons` (codes of MG-1363's
  [contract](../1363-mg-1363-privacy-provider-provider-request-send-preview-paylo-7/contracts/ceiling-verdict.md); empty when `ok`).
- **ProviderChainOptions::holdNextAfterRateLimit**: false by default; true for the studio's connections.
- **Refusal** `budget.rate_limit_wait`: kind limit-exceeded, no HTTP status, not sent; `retryAfterMs` holds the remaining wait.
