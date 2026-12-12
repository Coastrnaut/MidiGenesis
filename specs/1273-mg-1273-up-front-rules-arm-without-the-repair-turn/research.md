# Research: MG-1273

## R1 Rule text source
- Decision: `mgl::lintRules()` (catalogue order) then `planKitRules()`, one "- " line each, under the marker line
  "Rules for this plan (MG-1273 rule arms):".
- Rationale: these are the lint and constraint rules the repair turn draws on; listing ids and kit rule text is stable.

## R2 Arm construction
- Decision: build on `llmPlanRequest(base, model, maxTokens, reasons, PlanPromptOptions{}, lintText)`; append the block
  to the last user turn (first request for upfront; repair request for repair).
- Alternative: a new prompt catalogue entry (changes the frozen prompt catalogue; rejected).

## R3 Identity proof
- Decision: read the block back from the built requests (text after the marker line in the last user turn) and compare;
  the plan records `rule_text_identical`. A one-line planted edit must make it false.

## R4 Offline exercise
- Decision: `runRuleArmOffline` uses `checkLlmPlanReply` as the accept test, at most one repair for `repair`, none for
  `upfront`; refuses `!provider.isMock()` with orch.rule_arms.not_mock before any send.
