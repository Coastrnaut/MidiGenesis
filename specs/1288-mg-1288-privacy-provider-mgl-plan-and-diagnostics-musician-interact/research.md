# Research: MG-1288

- Decision: change `planBriefText` itself. Rationale: it is the single source of the brief text in the request and of
  the stored session brief (FR-006 keeps them equal). Alternative: strip lines in `llmPlanRequest` only (the stored
  brief would then differ from what was sent; rejected).
- Decision: gate on `defaults.planDecides`. Rationale: the registered-run client sets it false and must keep its bytes
  (FR-004); its prompt-kit test compares the bytes. Alternative: a new flag (needless).
- Decision: leave the line out rather than write "not stated". Rationale: the acceptance says no default is sent; the
  MG-1280 note already tells the planner it chooses unchosen values. Alternative: "Tempo: not stated" (adds words the
  planner may echo; rejected).
