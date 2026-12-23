# Data model: MG-1961

- StagedPlanFix: attempt (string), code (diagnostic code), rationale (<= 300 bytes), text (staged MGL, <= 64 KiB),
  refusedHash, stagedHash (Draft content hashes), passes (bool).
- Event `plan.llm.fix_staged` payload: schema `mg.plan.llm/1` (the planner's event schema), attempt, code, rationale,
  passes, refused (hash), staged (hash). Subject: the song id.
- State: the attempt stays `refused`; repeat staging appends another event; no revision or head moves.
- Refusal codes: orch.llmplan.unknown, orch.llmplan.not_refused, orch.llmplan.no_fix, orch.llmplan.repair_text,
  ws.service.read_only.
