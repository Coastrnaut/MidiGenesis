# Data model (MG-2181)

- **CheckpointRecord.session** (existing optional SessionId): now set when the writer has a session.
- **CheckpointOrigin**: `kind` in {verified, other_session, missing_session, unknown}; `sentence` (one plain sentence, no
  ids or paths); `session` (the recorded id, when any).
- **CrossRoleClash**: `jobA`, `jobB` (job keys, plan order), `finding` (MG-1471 LineFinding: parts, pitches, interval,
  bar, beat, section).
- **BatchReport.crossRoleClashes**: list in finding order; not part of digest().
