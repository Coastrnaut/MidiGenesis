# Data Model: MG-2057

No stored data changes. Read-only views:

- **Branch** (existing): id, name, kind (main, draft, alternative), head revision, archived flag.
- **Snapshot** (existing, `snapshot.read` result): `branch` (branch record), `revision`, `sequence`, `token`,
  `envelopeHash`, `planState`, `score` (canonical score object), `constraints`, `locks`.
- **song.read answer** (unchanged): `branch` = snapshot.branch.name, `revision` = snapshot.revision, `revision_token` =
  snapshot.token, `plan_state` = snapshot.planState, `summary` from the snapshot's score, `score` = canonical text of the
  snapshot's score when `include_score` is true.

Validation: a branch name must exist (else the shared handler's error code); the MCP input schema keeps its pattern.
