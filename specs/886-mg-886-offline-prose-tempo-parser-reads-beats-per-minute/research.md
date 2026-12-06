# Research: MG-886

- **Which parser.** Decision: fix `composer::tempoFromText`. Trace: `studio song create` -> `baseDraft` ->
  `composer::planDraftFromBrief` -> `toPlanBrief` -> `tempoFromText(b.prompt)` when the brief has no structured tempo.
  `ai::statedTemposInPrompt` (prompt compiler) is not on this path. Alternative: call the prompt compiler's current
  grammar from the brief; rejected (different range and context rules, would change existing prose results).
- **Announcement.** Decision: song create warnings (existing `inv.warnings`, text and JSON). Alternative: plan note in
  the stored plan; rejected (changes stored plan bytes).
