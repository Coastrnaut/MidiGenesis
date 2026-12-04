# Data model: MG-833

No schema change. Existing MG-485 tables are used.

- **Budget period** (provider_budgets, kind session): label `studio <yyyy-MM-dd HH:mm:ss>Z` (one per main window),
  limits all 0 (record only), currency = the Provider Studio price row currency (default USD). Created lazily before
  the first reservation (`openSession` keeps an existing one).
- **Provider attempt** (provider_attempts): session label, role (the request's role when set, else `composer_session`
  or `ai_song_flow`), provider profile (provider kind name), model, worst-case reservation, state
  reserved -> dispatched -> completed | failed_unsent | failed_sent | cancelled, or dispatched -> uncertain on
  recovery; reported tokens; cost estimate (micro-units) or unknown.
- **StructuredRequest.role** (in memory): 0..32 printable label; never serialised to a provider, never hashed; used
  only by the persistent ledger and audit labels. Invalid or empty -> the binding role.
- **Studio chain limits** (in memory): `BudgetLimits` = stricter(Provider Studio limits, derived limits) with
  maxRateLimitRetries 0; price table from the Provider Studio row.
