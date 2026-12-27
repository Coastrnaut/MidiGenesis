# Data model: MG-1835

- `SaveView.confirmedAtMs`, `SaveView.confirmDelayMs`: optional int64, set together by `SaveTracker::confirmedAt` only
  in state Saved; kept through pending, saving and failed; replaced by the next confirmed save. In memory only.
- `SaveBadge.confirmedAtMs`, `SaveBadge.confirmDelayMs`: copies; badge text unchanged.
- `LostSaveQuery.nowMs`: optional; when given, the read-back confirmation sets confirmedAt = nowMs, delay 0.
