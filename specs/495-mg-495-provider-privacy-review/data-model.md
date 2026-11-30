# Data model: MG-495

## Notice (docs/guides/provider-privacy-notice.md)
Sections: `## Before you enable a provider`, `## Claude (Anthropic API)`, `## Local server on this computer (LM Studio and Qwen example)`,
`## Approved server on another computer`, `## Offline native algorithms`, `## Sources and check date`.
Provider sections (first three after the intro) contain labelled lines: `**Recipient:**`, `**What is sent:**`,
`**What is never sent:**`, `**What the provider says:**`, `**What MidiGenesis does not know:**` (contains "unknown"),
`**What you can do:**`. Claude section cites S414, S415, S416; local section cites S417, S418, S419. Offline section
contains "no provider". File contains "2026-11-30".

## Review (docs/round3/research/provider-privacy-review.md)
Sections: Scope and non-goals, Divergence, Sources, Method, Data recipients, Findings, Follow-ups, Forbidden claims,
Limitations, Evidence status. Data recipients table rows `| <provider> | ...` with >= 4 rows (one per provider kind).
Follow-ups rows `| F<n> | ... | MG-xxx | not changed in MG-495 |`. Evidence status contains marker
"No statement in this review is observed provider behaviour; all provider facts are the providers' own statements."

## Blanket claim
Phrase from the list; allowed iff (line has S\d{3} cited from the register informing MG-495 AND an attribution:
`states`, `says`, `calls`, `according to`, or a double quote) OR inside `## Forbidden claims` of the review.
