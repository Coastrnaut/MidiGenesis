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

## The answer of `midigenesis_ws compose --json` and of `song.compose_draft`
| Field | Rule |
|---|---|
| cancelled | true only after a cancel, also when only the review was cancelled, before or after it began |
| time_stop | true only after the time limit |
| ok (command) | false after a cancel |
| report.cancel_stop (command) | the record above |

A message of the client (`LineInput::Line`): its text, whether it was too long, the request it cancels, if any. It leaves in the order it came.
