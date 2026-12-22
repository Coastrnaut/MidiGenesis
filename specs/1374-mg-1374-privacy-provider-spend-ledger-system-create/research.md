# Research: MG-1374

## R1 - Is AC-1 already implemented?

- Decision: yes in code; add the end-to-end role-path check only.
- Rationale: `runToolLoop` returns `tool.arguments_truncated` for any tool call in a `max_tokens` or
  `model_context_window_exceeded` reply, before any handler runs (src/ai/provider/toolloop.cpp:171-176); a parsed but cut
  call is refused too (MG-1954 comment). `askProvider` counts the cut-off answer and keeps `stopReasonRaw`
  (role.cpp:487-488). `ai.toolloop_truncated_code` covers the loop alone with scripted providers; nothing checks the role
  path with the ledger dispatch count and the workspace head together.
- Alternatives: re-implement in the role layer (rejected: duplicate rule).

## R2 - Where does the hidden maximum come from?

- Decision: replace three fixed clamps with `stepOutputLimit(budget, stepDefault)`: the configured limit when
  `outputLimitConfigured`, else `min(budget.maxOutputTokens, stepDefault)` (today's value for unconfigured roles).
- Rationale: specialist_util.cpp:155 (role commentary, 400), theorist.cpp:443 (commentary, 400),
  melody_specialist.cpp:222 (hooks, 600) clamp any configured limit. `roleProviderBudget` (role_configuration.cpp:196)
  is the only place that knows a limit was configured.
- Alternatives: remove the step defaults entirely (rejected: changes unconfigured roles' spend and records).

## R3 - Conservative input bound

- Decision: `conservativeInputBound(req)`: ASCII bytes of system prompt and turn text at ceil(bytes/2) x 1.25 (rounded
  up); every non-ASCII byte, tool declaration (name, description, schema dump), output schema dump, tool-call input dump,
  tool-result content and thinking block dump at 1 token per byte; 16 per turn as today; plus
  `kToolPreambleAllowanceTokens = 600` when `req.tools` is non-empty. Never below `estimateInputTokensUpperBound`.
  nullopt when a content block's `type` is not text, tool_use, tool_result, thinking or redacted_thinking.
- Rationale: byte-level tokenizers emit at most one token per byte, so the byte count bounds those parts regardless of
  script; the heuristic undercounted the MG-286 run by up to about 20 %, inside the 25 % tolerance used here
  (`kPreflightInputTolerance`). The provider documents a tool-use system prompt of a few hundred tokens when tools are
  offered; the implementer confirms the published figure from the official documentation (no provider call) and keeps
  600 or raises it, recording the source here.
- Source read 2026-12-22 (lead ruling of that day; https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview,
  pricing table "tool use system prompt tokens", read through a page fetch, no provider call): Opus 5.6 285 and Sonnet
  5.6 285, Opus 5.5 286 and Sonnet 5.5 286 with tool_choice auto or none; the any/tool column is blank for these four.
  Opus 5 286/406, Sonnet 5 354/474, Haiku 5.5 286/406, Opus 4.8 290/410; Opus 4.7 675/804 and Opus 4.6 497/589 are the
  only current models above 600. Tool definitions are counted on top of these figures (the bound counts them by bytes).
  Decision: `kToolPreambleAllowanceTokens = 600` stays as MidiGenesis's own allowance, named as such in its comment with
  this date and URL, because the page gives no any/tool figure for the newest models; it is above every documented figure
  for the 5.x models. For a request whose model has a documented figure above 600 (today Opus 4.7, 804, and Opus 4.6, 589
  is below), the bound uses that documented any/tool figure instead, from a short table beside the constant with the same
  source line; a model not in the table uses 600.
- Alternatives: exact tokenizer (rejected: none shipped, would be a new dependency); refuse all tool-heavy requests
  (rejected: blocks normal role work).

## R4 - Held fixtures

- Decision: the committed MG-286 copies (tests/fixtures/r6/spend_safety/mg286/wire.jsonl, dispatch + result lines) give
  reported counts; a new committed tests/fixtures/spend_limits/synthetic-requests.json holds Unicode-heavy and
  tool-heavy requests with their byte-level reference, labelled synthetic.
- Rationale: no agent may make a live call; synthetic references are worst cases, not provider counts.
- Alternatives: record new counts (owner/operator-run only).

## R5 - Workspace ledger reservation under caps

- Decision: `ReservationRequest` gains optional `boundInputTokens`, `boundCostMicros` and `boundUnknown`;
  `reservationFor` fills them; `admit` uses them (and stores them as the reservation) only when the binding session or
  role budget has `maxInputTokens > 0` or `maxCostMicros > 0`, and refuses `boundUnknown` there with
  `ws.budget.input_bound_unknown`.
- Rationale: FR-012 keeps budgets without those limits byte-identical; the ledger is the only place that knows the limits
  inside the write transaction.
- Alternatives: always reserve the bound (rejected: changes charges of uncertain attempts in uncapped sessions).
