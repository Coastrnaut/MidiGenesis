# Data Model: MG-4707

No stored data changes.

- **mayStartPaidWork**: `std::function<bool()>` from the open document; true when no song folder is attached; when
  attached, true only if the save tracker reports critical persistence available and the workspace is not read-only
  (lead decision 2026-12-25).
- **CliStudioRoute.recordFailed_**: bool latch; set when a call record write fails; cleared after the next successful one.
- **Pause refusal**: `{code: "persistence.paused", door, reason}`; reason is "song save failing" or "call record not
  saved".
