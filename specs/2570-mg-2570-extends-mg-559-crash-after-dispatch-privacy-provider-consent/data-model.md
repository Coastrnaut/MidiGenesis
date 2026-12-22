# Data model: MG-2570

- **RetryReport** (existing): `attempts` = provider calls made; `failures` gains "provider error (not resent): <text>"
  for the failed call. No new fields.
- **FallbackReport** (existing): `note` = "provider failed (<message>); algorithmic fallback", message containing
  "not resent".
