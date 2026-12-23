# Data Model: MG-4051

- **Fallback note** (`FallbackReport::note`, stored as the song's `planNote`): Claude route
  `provider plan rejected (<code>, <kind>) after <n> request(s); algorithmic fallback; nothing was sent again`; local route
  `provider failed (<message>) after <n> request(s); algorithmic fallback; nothing was sent again`. Both keep the substrings
  "algorithmic fallback" and the code that existing readers check.
- **Fallback notice**: one NotificationHub notice: "Compose: the AI plan failed - <note>. The song was made offline with the
  algorithmic planner." Status suffix: " - made offline: the AI plan failed (see notices)".
