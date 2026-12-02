# Research: MG-553 New user workflow

- Decision: the new-user journey proves that a first launch works offline with no account, key or server and that
  the song's primary copy is on the person's computer from the start (S932: local-first ideals of offline work,
  longevity and user ownership; servers optional, never the source of truth). Alternative: accept a legacy unsaved
  song as "first launch" (rejected: the work would not be durable until a manual save).
- Decision: count credential writes and prompts rather than reads; status displays may read the store without
  requiring anything (constitution III).
- Decision: an unreachable workspace-creation command is a gap with owner MG-448, not a failure and not a pass
  (MG-552 gap rule; S931 binary outcome per condition).
- Decision: reuse the MG-552 harness and report schema with an additive `acceptance` array per run.
