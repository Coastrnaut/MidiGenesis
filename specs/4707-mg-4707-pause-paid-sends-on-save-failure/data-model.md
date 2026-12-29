# Data Model: MG-4707

No stored data changes.

- **mayStartPaidWork**: `std::function<bool()>` from the open document; false while the save tracker
  reports a failed save or the workspace is read-only (lead decision 2026-12-25). A song without a song folder has neither, so this
  check says true; a second check, asked for requests that may cost money, then says no (FR-010, ruling 369).
- **CliStudioRoute.recordFailed_**: bool latch; set when a call record write fails; cleared after the next successful one.
- **Pause refusal**: `{code: "persistence.paused", door, reason}`; reason is "song save failing", "song read-only", "song has no folder" or "call record not
  saved".
