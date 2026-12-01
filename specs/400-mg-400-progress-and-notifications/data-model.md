# Data model: MG-400

- **Notice**: id (1..), key (coalescing key, e.g. "save", "job:7", "status:<text>"), severity (Info | Success |
  Warning | Error), source (Status | Job | Save | Export | Provider), title, happened, safe, notSaved, actions (id,
  label), details, count (>= 1), sticky (Error by default), resolved, timeMs (caller clock).
- **NotificationCenter**: notices (newest first, at most 200; when full, the oldest resolved or non-sticky notice is
  dropped; unresolved sticky errors are never dropped), banner = most severe unresolved notice with severity >= Warning
  (newest wins on ties).
- **JobCounts**: queued, running, done, failed, cancelled, timeout (from the job manager's state strings; unknown
  strings ignored).
- View data only; never saved in the song, workspace or settings.
