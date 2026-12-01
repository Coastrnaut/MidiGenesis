# Research: MG-493 Provider failover policy

## R1 Which failures pause

- Decision: rate_limited (429), spend_limit (402 billing, 429 spend cap with error_code enforced_spend_limit_reached,
  400 user-set spend limit as mapped by MG-177) and overloaded (529) pause. S531: rate and spend limits are per
  organization; the spend-cap 429 has no retry-after and retries fail until access resumes; a user-set limit answers
  400. S400: 529 means the API is temporarily overloaded.
- Rationale: these are account-level conditions; automatic retries or another account would only spend more or evade
  limits.

## R2 Authentication

- Decision: unchanged. 401/403 with key-file accounts -> the existing AccountFailoverProvider tries the next usable
  account of the same provider; without key-file accounts -> fail. The policy only classifies.

## R3 Persistence without a migration

- Decision: workspace events (kind <= 64, subject = 40-char attempt id, JSON payload <= 16 KiB) store pauses and
  resolutions; pending = paused without a later resolution for the same attempt. Avoids a new migration (the next
  number belongs to durability work).

## R4 Accounting

- Decision: wait-and-retry reserves a new MG-485 attempt with the original attempt's session budget, role, profile,
  model and reserved usage; the new attempt id is in the resolution. No hidden retry exists.

Sources: S400 (Claude API errors, reused), S531 (rate limits, reused).
