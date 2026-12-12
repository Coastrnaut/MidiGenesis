# Research: MG-1128

- R1 Continuation form. Decision: resend the conversation with the cut-off reply as the assistant turn plus one
  fixed user turn "Continue the plan exactly where it stopped; do not repeat any text." Rationale: works for Claude
  and OpenAI-compatible local servers alike; no provider-specific prefill needed. Alternative: assistant prefill
  (rejected: not portable to the local server).
- R2 Default plan limit. Decision: 16000 Claude; local keeps its role limit (implementation default: 8192 would lower
  the local plan from 32768); capped at the model's known limit. Rationale: b6 stops
  were at exactly 8192; 16000 roughly doubles the room at bounded worst-case cost.
- R3 Single code. Decision: the planner maps both the empty-text (`response.truncated` after normalizeResponse) and
  the text case to `provider.max_tokens`; the runner logs the outcome code once. Role calls unchanged (MG-1141).
- R4 Uncertain continuation. Decision: the existing request record (digest before send) plus the ReplayProvider
  checkpoint mark it sent; with no answer it ends as `uncertain`, never resent.
- R5 Observability source. Decision: the coordinator's per-role loop results and WireState entries already hold
  turns and roles; the runner copies them into result.json; a counter counts `budget.tokens` refusals.
