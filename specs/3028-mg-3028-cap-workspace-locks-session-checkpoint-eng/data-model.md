# Data Model: MG-3028

## FullSongOptions (new member)
| Field | Rule |
|---|---|
| cancelRequested | `std::function<bool()>`; empty = never cancelled (unchanged behaviour); asked before every part, before the time check |

## CancelStop (= TimeStop shape), FullSongReport::cancelStop
| Field | Rule |
|---|---|
| message | "the compose was cancelled; it stopped before the next part" |
| completeSections | ascending; every window Merged or Analysis |
| lastCompleteSection | the last of completeSections; absent when none ("last playable section") |
| remaining | windows with outcome Cancelled, plan order: section, track, fromBar, toBar (1-based inclusive), stage, key |

Set only when at least one window is Cancelled. JSON `cancel_stop` (same keys as `time_stop`) only then.
