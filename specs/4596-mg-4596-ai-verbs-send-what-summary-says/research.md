# Research: MG-4596

- Decision: rename in the verb text builder, not in the routes.
  Rationale: the preview, the rights hash and both routes use the built text byte for byte; one place keeps them equal.
  Alternatives: set `req.songTracks` in each route so the privacy filter renames (R157 shows no route sets it). Rejected: the filter
  runs after the preview and the hash, and it never changes the title.
- Decision: reuse the MG-611 role aliases.
  Rationale: the same names as the contextual actions; already tested for collisions.
  Alternatives: a new naming scheme. Rejected: two schemes would confuse replies and tests.
- Decision: keep the whole song in the request.
  Rationale: owner rule, the AI must see the notes. The text changes instead (FR-005).
- Decision: owner gate on FR-003 and FR-005.
  Rationale: CLAUDE.md: any change to text sent to an AI or a shown statement needs the owner's yes.
