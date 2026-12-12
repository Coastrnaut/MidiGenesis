# Contract: rule arms (MG-1273)

- `planRuleText()`: marker line + "\n" + one "- <rule>" line per lint rule then per kit rule.
- `ruleArmFirstRequest(base, arm)`: repair -> llmPlanRequest(base) unchanged; upfront -> the same with "\n\n" + rule
  text appended to the last user turn.
- `ruleArmRepairRequest(base, reasons, lintText)`: llmPlanRequest(base, {}, default tokens, reasons, {}, lintText) with
  "\n\n" + rule text appended to the last user turn (repair arm only).
- `extractRuleText(req)`: the text from the marker line to the end of the last user turn; "" when absent.
- `planRuleArms(base)`: the run plan of data-model.md; rule_text_identical = extract(upfront first) ==
  extract(repair request built with a placeholder reason) == planRuleText().
- `runRuleArmOffline(base, arm, provider)`: refuses non-mock (0 sends); sends the first request; accept if
  checkLlmPlanReply ok; repair arm sends at most one repair request built from the check's reasons.
