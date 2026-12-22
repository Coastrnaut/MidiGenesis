# Contract: capped request without an output limit (MG-2353)

- Trigger: limits.maxCost > 0 or maxOutputTokens > 0 or maxTotalTokens > 0, and request max_tokens <= 0.
- Outcome: failure kind `invalid_request`, code `budget.max_tokens_missing`, message "this request states no positive
  output limit (max_tokens), so its worst case cannot be bounded by the cost or token cap; nothing was sent".
- Nothing is sent; the over-cap approver is not asked; no cap hit; one not-sent attempt is recorded.
