# Data Model: MG-1954

## Failure code `tool.arguments_truncated`
- kind: LimitExceeded; retryable: false
- message: "a tool argument was cut off by the output limit (<stop raw>)" plus the tool name when known
- produced by: the shared classifier (compatible and streamed routes) and the loop (limit stop with tool calls)

## Failure code `tool.budget_exhausted`
- kind: LimitExceeded; produced before any send when budget left <= 0; providerCalls unchanged

## ToolLoopOptions additions
| field | type | default | rule |
|-------|------|---------|------|
| outputBudgetTokens | int64 | 0 | 0 = off (byte-identical behaviour) |
| minToolCallTokens | int64 | 0 | budget left < this (and > 0) withholds tools |

## ToolLoopResult addition
| field | type | default | meaning |
|-------|------|---------|---------|
| toolsWithheld | bool | false | at least one request was sent without tools because of the budget |

## Tools-withheld event (ToolLoopEvent)
- iteration = the request's iteration; tool = ""; executed = false; isError = false;
  note = "tools withheld: budget left <N> < minimum call <M>" or "tools withheld: usage not reported"

## Budget state (per loop)
- spent = sum of reported output tokens; proven = every reply so far reported usage
- left = budget - spent; withhold when budget > 0 and (left < min or !proven); stop when budget > 0 and left <= 0
