# Data model: MG-550 Startup/resume performance

- **OpenPhase**: lock, database, head, recovery_scan, recovery, session_start, services, done (ordered); text; start
  fraction 0, 0.05, 0.15, 0.6, 0.75, 0.85, 0.95, 1.0; cancellable = phase before recovery.
- **OpenObserver**: function(phase) -> continue? (false = cancel request, honoured only when cancellable).
- **Report** `mg.startup.resume.v1`: metadata; rows {case, operation (open | open_after_unclean | import_mgproj |
  import_smf | import_archive), runs_ms[5], p50_ms, p95_ms, max_ms, phases_ms (opens: median per phase), effects_verified}.
Nothing new is persisted in workspaces.
