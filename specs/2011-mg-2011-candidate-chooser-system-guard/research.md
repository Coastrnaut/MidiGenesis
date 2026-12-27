# Research: MG-2011
- Decision: guard in the workspace layer. Rationale: every caller (studio, CLI, MCP, orchestration) promotes through `WorkspaceService::promoteCandidate` or `DocumentBridge::promote`; the rejection fold already lives in ws (storage_budget.cpp). Alternative: guard in orch::keepAsAlternative only (bypassed by direct service calls and commitPromotion).
- Decision: check inside the commit transaction for accept; keep-as-alternative unguarded per MG-509 (gated contract). Rationale: no race between reject and promote. Alternative: check before the save (race).
- Decision: one code `ws.promote.rejected`. Rationale: one rule, one message; follows ws.promote.candidate/hash naming.
