# Data model: MG-1974

- **OutlinePlanOptions**: prompt (PlanPromptOptions), outlineMaxTokens (default 4096), detailMaxTokens (default 1024),
  maxHarmonies (default 32).
- **OutlinePlanStep**: kind (`outline` | `detail`), harmony (name, empty for outline), sections (names using it),
  requestDigest (SHA-256 of the canonical request), stopReason (provider stop reason text).
- **OutlinePlanResult**: ok, reason (`""` | `record_refused` | `send_failed` | `outline_truncated` | `detail_truncated` |
  `detail_missing` | `too_many_harmonies` | `plan_refused`), mgl (assembled), check (LlmPlanCheck), steps.
