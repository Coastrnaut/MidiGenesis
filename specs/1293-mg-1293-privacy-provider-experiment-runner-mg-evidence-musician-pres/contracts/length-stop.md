# Contract: no-answer length stop (MG-1293)

`normalizeResponse` on an ok reply with stop reason MaxTokens, blank text and no tool calls returns ok = false with
failure {LimitExceeded, "response.truncated", message, 200}; the usage is kept. Message:

- usage reported and reasoningReported: "the output limit was reached before any answer was produced: R of the O
  output tokens were reasoning tokens; raise the output limit"
- usage reported, no breakdown: "the output limit was reached before any answer was produced (O output tokens); the
  provider did not report how many were reasoning tokens; raise the output limit"
- usage not reported: "the output limit was reached before any answer was produced; the provider did not report its
  token counts; raise the output limit"

`adviseFailure` for code `response.truncated`: title "Answer cut off", remediation "The output limit was used up before
any answer: raise the output limit. The message says how many output tokens were reasoning when the provider reported
it." The unknown case never contains "reasoning used", "spent on hidden reasoning" or "reasoning models use".
