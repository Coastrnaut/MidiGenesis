# Research: MG-1293

- Decision: a separate boolean on `TokenUsage`. Rationale: `reasoningTokens = 0` already means both "zero" and "not
  reported"; a mark keeps existing readers unchanged. Alternative: `std::optional<int64_t>` (would change every reader
  and stored row; rejected).
- Decision: message built in `normalizeResponse`. Rationale: every adapter already routes through it (MG-177/178), so one
  change reaches all surfaces. Alternative: per-surface wording (drift; rejected).
- Decision: Claude API replies leave the mark unset. Rationale: the Messages API reports thinking within output_tokens
  without a separate count (MG-178 notes), so the breakdown is genuinely unknown there.
