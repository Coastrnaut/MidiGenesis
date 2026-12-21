# Data Model: MG-1330

- `StructuredRequest::cachePrefix` (bool, default false; hashed only when true).
- `BatchRouteInput`: optedIn (bool), consentRecorded (bool), limits (BudgetLimits), spent (BudgetTotals), estimate
  (PreflightEstimate).
- `BatchRouteDecision`: allowed (bool), code ("" | batch.not_opted_in | batch.consent_missing | batch.over_cap |
  batch.cap_unchecked), message, capChecked (bool).
