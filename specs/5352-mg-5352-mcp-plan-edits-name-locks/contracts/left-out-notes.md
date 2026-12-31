# Contract: left-out notes and refusals of plan edits

In the answers of `candidate.create`, `edit.preview`, `edit.apply`, `generator.apply`, `rhythm.apply`, `melody.apply_motif` and `workspace.revise_song`, and in each kept
result of `evolve.search`:

```json
"dropped_notes": [{"track": "BASS", "bar": 1, "beat": 1, "pitch": 36, "reason": "overlaps a kept note of the same pitch"}],
"dropped_note_count": 1
```

Bar and beat count from 1. At most 200 entries; the count has all. Both are absent when nothing was left out, and always with `context` or `context_section` in
`generator.apply`.

A refused transaction: `<code>: <message>; <advice>`, or `<code>: <message>` when the message has no advice. For the codes `mgl.tx.locked_…` then
`. Only the person can unlock it: ask them, or change another part.` The code before it (`mcp.workspace.transaction_refused`, `mcp.edit.refused`) stays.
`mcp.harmony.locked_bar`, the refusal of `harmony.apply` before any edit, ends with the same sentence.
