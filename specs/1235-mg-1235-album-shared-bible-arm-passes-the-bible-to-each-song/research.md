# Research: MG-1235

- Decision: apply the bible to the plan's KEY and TEMPO statements before compiling. Rationale: those are the bible
  fields every E31 bible holds (keys, tempo band) and the album checks measure; the change is visible in the song hash.
  Alternatives: post-compile transposition (changes notes without the plan saying so), motif insertion (needs a musical
  placement rule; follow-up).
- Decision: nearest key on the circle of fifths via the existing `keyFlowDistance`; ties to the earlier bible key.
  Rationale: reuses the album relation metric; deterministic.
- Decision: bible id = `bible-` + 16 hex of SHA-256 of the canonical bible JSON (the bible part of `albumToJson`).
- Decision: request digest = the audit `requestHash` of the song's request. Rationale: the same digest the provider
  audit uses, so a log line can be matched.
- Decision: the bible text goes in the request's system text as one block starting `Album bible <id>:`. Rationale:
  visible to any provider; a mock can check it; the no-bible arm sends the same system text without the block.
