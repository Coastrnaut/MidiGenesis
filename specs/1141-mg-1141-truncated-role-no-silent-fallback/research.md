# Research: MG-1141

- R1 Where to classify. Decision: in `askProvider` (role.cpp), which sees every response of a role (the single
  request directly, tool-loop turns through LoopBudgetGuard). Rationale: the stop reason is lost after the role turns
  a failure into a text reason. Alternative: parse reason texts in the coordinator (rejected: brittle text matching).
- R2 Code mapping. Decision: truncated (stop MaxTokens, or `response.truncated`, or `tool.truncated` whose last stop
  was MaxTokens); context_exhausted (stop ContextWindowExceeded, `context.exhausted`, or `tool.truncated` after a
  context stop); refusal (stop Refusal); invalid_answer (answer not JSON / not an object, or any role-level rejection
  of an accepted answer); budget (`budget.*` codes, call or token budget exhausted before sending); cancelled;
  policy (payload not minimized, consent or policy refusals); provider_failure (everything else).
- R3 Announcement. Decision: a `fallback` log event per fallback outcome in `Coordinator::account`, with the warning
  text `offline fallback (announced): role <role>: <reason>` built by the runner from the outcomes (the studio planner
  wording). Rationale: one source; every coordinator caller gets the log event.
- R4 Byte identity. Decision: provenance JSON gains keys only when a fallback or truncation happened; the aisong
  record adds fields only. Rationale: FR-007.
- R5 Q11 oracle. Decision: `mg_oracle_q11` built from its own main.cpp plus the oracle family's JSON reader; planted
  pairs under tests/oracles/q11/cases with an expected table. Alternative: a Python check (rejected: C++ tooling rule).
