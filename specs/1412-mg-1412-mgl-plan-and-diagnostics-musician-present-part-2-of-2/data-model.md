# Data model

- **PlanValues**: `bars` (bar numbers, else durations), `from` (where the word before the caret starts), `items` (bars in
  number order; durations from long to short).
- **CompletionKind**: gains `Bar` and `Duration` (names "bar" and "duration"); `CompletionResult.context` can be `bar` or
  `duration`.
- **Fix** (MG-750, unchanged form): a one-line rationale naming the item and the line, and one text edit.
