# Research: MG-404 Session view restore

Sources S764, S765; note docs/round3/research/mg-404-session-view-restore.md.

- Decision: the view is a versioned view preference row (scope = branch, key `shell.view`) written with one UPSERT,
  never a revision. Rationale: S764 (UPSERT on the primary key), S765 (runtime state is app data, separate from user
  data; version the format). Alternatives: view in the revision/history (changes the music revision), view in the
  per-user settings only (loses the per-branch, per-project scope and does not travel with the workspace).
- Decision: legacy .mgproj views in per-user settings keyed by a path hash. Rationale: privacy (no path in settings
  values or keys).
- Decision: damaged or foreign-version values are ignored, not repaired. Rationale: S765 (versioning).
