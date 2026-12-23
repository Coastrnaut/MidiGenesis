# Research: MG-2464

- **Decision**: edited tracks come from `ws::diffVersions(base, candidate)`: the union of `VersionDiff::tracks` and the from/to tracks of `VersionDiff::notes`.
  **Rationale**: the version diff (MG-383) already compares by stable id and is deterministic; a note-only change leaves `tracks` empty, so note changes must be included.
  **Alternatives**: comparing whole track hashes (new code, same answer); trusting the model's stated track (unverified).
- **Decision**: missing operations are read from `ToolLoopResult::log` after the loop (events not executed, note "unknown tool").
  **Rationale**: the strict loop already refuses unoffered names before any handler runs (MG-174); reading its log changes no refusal behaviour.
  **Alternatives**: wrapping the loop to intercept calls (touches the loop, more risk).
- **Decision**: song binding checks the base revision against the bound song's store (`snapshotAt`) and the bound workspace id.
  **Rationale**: profile-level isolation (role name) cannot tell two songs apart; the workspace id can.
  **Alternatives**: passing the song id as a tool parameter (the model could choose it; MG-361 forbids identity fields in schemas).
- **Decision**: session binding lineage uses the footprint tracks of the `ProposedChange`.
  **Rationale**: the session binding stages a change request, not a stored candidate; its footprint already names the tracks it touches.
