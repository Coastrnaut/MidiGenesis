# Contract: the song-span check of a reservation

## Ledger (mg_core)
- `ReservationRequest::span` (optional SongSpan). With a span, `reserve()` and `check()` first run the existing admission, then the
  span rule, in the same transaction (reserve) or snapshot (check).
- Where the count starts (FR-014, rulings 480, 481, 484): the newest `budget.count_restarted` event (Start a new count) that holds
  its place (payload `attempts`: the number of attempts each session budget held at the press, in `sessionBudgets()` order;
  `renewals`: the number of `budget.renewed` events of the studio periods then) governs while no renewal came after it: the
  attempts of each period at or after its place count. Otherwise the newest by time of the renewal, the span's `countFrom` (the
  kept first-check moment, `song-limit-count.txt` beside the person's settings) and an old press without a place.
- `ws.budget.song_count_unknown`, nothing inserted: the kept moment can't be read or can't be written (the span carries the
  cause), or, where only a time decides the start (the kept moment or a renewal), this computer's clock is behind it.
- Span rule, per limit that is not 0, with `used` = the song total since the start above for the span's way (research R2/R3):
  - requests: used.requests + 1 > maxRequests → `ws.budget.song_exceeded`, dimension `requests`, budget `song`.
  - tokens: used.input + used.output + request input + retained + request output > maxTotalTokens → same code, `total_tokens`.
  - cost: request cost unknown, or any counted row's cost unknown → `ws.budget.song_cost_unknown`, `cost`;
    used.knownCost + request cost > maxCostMicros → `ws.budget.song_exceeded`, `cost`.
- Any store error while summing is returned as is (never a total of zero); nothing is inserted.
- Invalid span (prefix, way, places, limits out of range) → `ws.budget.text` / `ws.budget.limits`, nothing inserted.

- `startNewSongCount(label, actor)`: a person only (`ws.budget.not_permitted` otherwise); writes the event with its place in the
  same write transaction.

## Budget layer (ai, Qt-free)
- `BudgetLimits::songReadOnly` (ruling 483): when not empty, every request is refused first with `budget.song_read_only`,
  LimitExceeded, message = `songReadOnlyText()`, before anything is held; `stricterLimits` keeps it; `readOnlyRefusal()` names it.
- `SpendCount::startNewCount()` (ruling 485) forgets what was booked and what finished batches used; `setBatches` then counts only
  what the batches used after it; open batches stay held.
- `withoutCountFilePath(text)` (FR-018): the count file's path becomes "song-limit-count.txt beside the studio settings"; used
  for every limit text the song keeps (role limit text, the coordinator's offline reason, the attempt's limit text).

## Decorator (PersistentBudgetProvider)
- `BudgetBinding::span` is copied into every reservation it builds (`reservationFor`), so adopted reservations (MG-494) carry it.
- `ws.budget.song_exceeded` / `ws.budget.song_cost_unknown` / `ws.budget.song_count_unknown` → failure `budget.persistent_refused`, LimitExceeded, message = the
  ledger's sentence unchanged; nothing sent.

## Studio window
- enterInSongRecord sets the span from the chain's limits (`o.budget`, the stricter of the two pages, MG-4735), its places, the
  way of the chain and the currency; the window's own period keeps record-only limits. `countFrom` reads the kept moment again
  before every reservation.
- A song open read-only in the window: enterInSongRecord sets `songReadOnly` for every role but `connection_test` and
  `status_check`; the factory clears it for a destination that is not paid per request; the AI verbs route refuses with it
  before it keeps any record.
- Both pages show Start a new count (`studioNewCount`, `paramsNewCount`) with its sentence; the text under the limits names the
  start of the selected way's count.
- providerProfile of the binding and of the audit port = "<kind>:<profile id>" when derivable (research R3).

## Words (owner texts; every row is in C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md)
- "it could go past your <request|token|cost> limit of N[ CUR] (this song used U in its studio windows since <yyyy-MM-dd HH:mm>
  UTC | since you started a new count on <…> UTC | since the renewal of <…> UTC, this request up to W); nothing was sent. The
  limit is set in <place>; raise it there, or choose Start a new count beside it to count this song again from 0" (rows 9, 10).
- "your cost limit of N CUR cannot be checked: this model has no price; nothing was sent. Enter a price in the Provider studio
  (Cost and budget), or remove the limit in <place>" (row 26); "...: an earlier request of this song has no known price; nothing
  was sent. Remove the limit in <place>, or choose Start a new count beside it to count this song again from 0" (row 27).
- "your limits cannot be checked: the start of their count in <file> is damaged; nothing was sent. Repair or remove that file"
  (row 11); "...: the start of their count cannot be written to <file> (<reason>); nothing was sent. Make sure that MidiGenesis
  can write to that folder" (row 31); "...: this computer's clock is behind the start of their count (<…> UTC); nothing was
  sent. Set the clock right, or choose Start a new count beside your limits to count this song again from 0" (row 33).
- "this song is open read-only in this window, so what a paid request uses could not be counted for it; nothing was sent. If
  another window or program has the song open, send from that window, or close the window or program. Then close this window
  too, start the studio again and open the song" (row 32; finding 15: a window keeps its song until it closes; finding 18: another
  program, such as the MCP server with write access, can hold it too).
