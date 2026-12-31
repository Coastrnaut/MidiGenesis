# Contract: cancel stop (MG-3028)

```text
// FullSongOptions
std::function<bool()> cancelRequested;   // empty = never
// full_song_workflow.h
inline constexpr const char* kCancelStopCritique = "skipped_cancel";
using CancelStop = TimeStop;
// FullSongReport
std::optional<CancelStop> cancelStop;    // JSON "cancel_stop": {message, complete_sections, last_complete_section, remaining[]}
```

A part refused by the cancel returns `orch.parallel.cancelled` -> JobOutcome::Cancelled, writes nothing and sends nothing.
Reports without a cancel and time-stop reports keep their bytes. Main is never changed by the workflow.

## The way in (FR-006, FR-007)

- `midigenesis_ws compose`, one Ctrl+C: exit 5. Text: `cancelled: MESSAGE`, `complete sections: ...`, the missing parts, the draft.
  When only the review was cancelled, the first line is `cancelled: the review stage did not run: the compose was cancelled`; no part is listed.
  A second Ctrl+C ends the program at once with exit 5 and without that list.
- `song.compose_draft`, `notifications/cancelled` with the running request's id: the usual answer with `cancelled: true`, `complete: false` when a
  part is missing, and a `note` that names the missing parts. Another id changes nothing.
- A stage that fails: the command prints the stage, the error and the kept drafts and returns the exit code of that error; with `--json` they are
  in `error` and `report.stage_failure`. The tool returns an error with the same text.
