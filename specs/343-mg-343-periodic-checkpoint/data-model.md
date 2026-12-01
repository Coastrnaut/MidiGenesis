# Data model: MG-343 Periodic checkpoint

No schema change. Stored: one `checkpoints` row per write (branch, head revision, draft blob hash, reason
timer|stage|close|manual, created_at) and a `checkpoint.created` event (MG-322). The draft blob is the canonical
`mg.studio.drafts/1` bundle (MG-328).

Draft keys used by the studio: `mgl.source` (MGL editor text), `composer.session` (MG-330 session record),
`session.view` (studio view: selected track). Reserved and refused: `candidate.*`, `proposal.*`, `result.*`.

In-memory `CheckpointView`: dirty, checkpoints, failures, lastAttemptMs, last (record), error (sticky).

```text
clean --setDraft(changed)/eraseDraft--> dirty --tick(now >= lastAttempt+interval)--> write
write ok --> clean (error cleared)        write failed --> dirty + sticky error (+ tracker failed unless read-only)
stage/close/manual: write at once, from any state
```
