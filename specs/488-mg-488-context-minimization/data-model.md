# Data model: MG-488

| Entity | Fields | Rules |
|---|---|---|
| ContextScope | tracks, startBar, bars, constraints, widerContext, privateTracks, privateRegions, maxNotes | tracks non-empty (`context.empty_selection`), every id exists (`context.unknown_track`), startBar >= 0 and bars >= 0 (`context.bad_range`), maxNotes 1..20000 (`context.bad_limits`), at most 16 constraints of 400 characters each (longer ones are capped, extra ones refused with `context.bad_limits`). |
| PrivateRegion | track (0 = every track), startBar, bars (0 = to end) | A note is private when its track matches and its start bar is inside the region. |
| ScopedContext | context (JSON), text, sharedTracks, sharedNotes, lockedNotes, withheldPrivateTracks, withheldPrivateNotes, truncated, wider, report | Deterministic for equal input. |
| PrivacyPolicy (extended) | allowRawMedia (default false) | When false, the privacy layer refuses raw media (`privacy.raw_media`). |
