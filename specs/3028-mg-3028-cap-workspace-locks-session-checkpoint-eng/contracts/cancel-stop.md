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
