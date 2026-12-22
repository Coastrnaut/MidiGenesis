# Research: MG-2577

## R1. What "the plan" needs
- Decision: the full-song workflow's planned input per request (FullSongOptions::inputTokenEstimate, 2,000) plus the derived
  output limit per request; a constant kPlannedRequestInputTokens = 2000 in model_parameters.h, settable on the panel.
- Alternatives: estimating the actual prompt (rejected: the plan is not built when the panel is shown).

## R2. Authority of a limit
- Decision: authoritative = source models_api, local_server or override; capability_table and default are assumptions.
  Note: a local server without a separate output ceiling reports the loaded context as the ceiling with source local_server;
  that stays authoritative (the server's own number).
- Alternatives: changing describeParameters (rejected: changes panel rows and their tests).

## R3. Proof of the wire
- Decision: ProviderParameterStore saves into a temporary settings file; loadProviderSettings gives claudeEffort; the body
  comes from buildMessagesBody with that effort (the same call the Claude adapter makes).
