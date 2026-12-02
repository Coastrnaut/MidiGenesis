# Data model: MG-554

No new report fields: the journey uses the MG-552 report and the MG-553 acceptance records.

- **Acceptance conditions**: `shared_revision` (every edit and the accepted comparison form one chain on the active
  branch), `no_inactive_track_change` (each edit changed only the track active when it was made). Status met / not_met
  per run, evidence lists the versions and tracks.
- **Edit record** (in step detail text): active track id, head before, head after, tracks changed.
