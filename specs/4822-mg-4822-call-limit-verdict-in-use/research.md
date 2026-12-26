# Research: MG-4822

- **Decision**: the check runs in `studio role run`. **Rationale**: it is the product's tool loop with a limit, a final turn and a counter at the provider
  (`SendCounter`, MG-1319), and its result is read by people and agents. **Alternatives**: the studio's role loops: their guard sits above the chain and has no
  second count, so the check would compare a number with itself.
- **Decision**: the run without a budget session goes through the same counter. **Rationale**: today it bypasses it, so the count would be 0.
- **Decision**: a loop that ended with a refusal made on this computer has one call taken off its own count before the check (`failedBeforeSending`).
  **Rationale**: the loop counts the attempt, the provider never sees it; only the last call of a loop can be one.
- **Decision**: reserved requests are the ledger attempts of the run, or the limit plus the final turn without a session. **Alternatives**: always the limit
  plus one: with a session it would hide a request without a reservation.
- **Decision**: a chain option, set by the studio, switches on the hold. **Rationale**: the hold belongs to one budget layer; the factory route and
  `studio critique` build a chain per request, so it would do nothing there. **Alternatives**: switching it on for every chain without retries: it would change
  the key test of the setup page and the paid-run driver.
- **Decision**: a remaining hold above `maxRetryWaitMs` is refused with the new code `budget.rate_limit_wait`, kind limit-exceeded. **Rationale**: the policy
  already says that a longer wait is not taken; a silent wait of an hour looks like a hang. The kind is the one of every refusal before sending, so
  `failedBeforeSending` needs no change. The code differs from `budget.pace`, because only this refusal keeps Retry this step.
- **Decision**: the AI song tab waits the pause out before it stores the request. **Rationale**: a request stored first and held back afterwards has no answer when the
  program ends, and the restart must call that outcome unknown. **Alternatives**: a stored mark "held back" that is taken away when the request leaves: a second write
  between the wait and the send, in which a crash or a failed store would call a sent request unsent.
- **Decision**: the budget layer answers how long it holds the request, the page asks ten times a second. **Rationale**: only that layer knows it, the answer needs no
  callback from the sending thread, and a page that is closed asks no more. **Alternatives**: the page computes the wait from the 429 itself: it would say "waiting" also
  where nothing holds the request.
- **Decision**: the hold stays after the refusal and after a cancel, and ends with the time. **Rationale**: the provider's wait does not depend on what the
  person does here.
