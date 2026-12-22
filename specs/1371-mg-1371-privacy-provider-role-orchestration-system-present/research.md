# Research: MG-1371

## R1 Where the line goes
- Decision: the `text` of the results turn built at toolloop.cpp:192, set just before it is appended (:246).
- Rationale: both adapters already send it after the tool results (claude.cpp:96, llm.cpp:528); the system prompt and
  the first turn stay unchanged, so the cached prefix (MG-1330/1368) is unchanged.
- Alternatives: a separate user turn: breaks the tool_result-first rule on the Claude route; the system prompt:
  changes the cached prefix each turn.

## R2 Which number of calls
- Decision: `c = maxIterations - iteration`, where iteration is the call just answered; the next request is call
  `iteration + 1`, so `c` counts it. Not shown when `c == 0` (no further call in the limit; the final turn adds nothing).
- Rationale: matches SC-001 (limit 4: 3, 2, 1).

## R3 Tokens
- Decision: when `outputBudgetTokens > 0`: `t = outputBudgetTokens - out.usage.outputTokens` after adding this reply's
  usage; when usage was not reported for any reply so far (`usageComplete == false`), "output tokens left unknown".
  A value at or below 0 is not shown: the MG-1954 check stops the loop before the next send anyway.

## R4 Wording
- Decision: fixed English: `Budget: 3 of 4 calls left; about 2500 output tokens left.` No time, date, duration or
  money word; "left" is the only budget word.
- Alternatives: localised text: the request language is English everywhere else in the tool loop.
