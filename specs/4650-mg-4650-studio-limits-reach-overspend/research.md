# Research: MG-4650

## R1. Where the check runs
- **Decision**: inside ProviderBudgetLedger::reserve() (and check()), in the same write transaction, after the existing admission.
- **Rationale**: FR-005 needs check and reservation in one step; the ledger already reads and writes in one transaction, so two
  windows of one song are serialised by the store.
- **Alternatives**: a window-side pre-check with a read (two windows could both pass); a second "song" session budget that all
  windows share (would mix rows of two windows into one period and break MG-833).

## R2. Which rows count
- **Decision**: session budgets whose label starts with "studio " (both stored forms); their attempts after the start of the
  song's count (FR-014): after the newest Start a new count by its place in the record (ruling 484), else created at or after the
  newest by time of the renewal (`budget.renewed` of one of those budgets) and the kept first-check moment (rulings 480, 481);
  attempts still open (reserved, dispatched) whatever their time;
  (Superseded wording: "created after the newest `budget.renewed` event", before rulings 480, 481 and 484.)
  charged by attemptCharge (open and uncertain at their reservation, released ones at zero, unknown cost never as zero).
- **Rationale**: Clarifications Q1/Q2; the ledger's own charge rule keeps the view and admission in agreement (MG-463).
- **Alternatives**: every session budget of the song (would count CLI campaigns that have their own limits); attempts of periods
  created after the renewal only (an attempt made in an older window after the renewal would be missed).

## R3. The way (Claude or a local model) and the profile id
- **Decision**: the attempt's and audit row's profile text is "<kind>:<profile id>" (for example "claude:pp_0123456789abcdef",
  at most 36 bytes) when deriveProfileId(kind, origin, model) can be computed, else "<kind>" as today. The span check counts a
  row for the way when its profile text equals the kind or starts with "<kind>:". The audit row's providerKind stays as it is.
- **Rationale**: MG-4735 keeps one count per window and way (local_model_own_count); a bare "pp_..." id could not tell the way
  of an old row. The id alone is a hash, so the kind beside it keeps the cost view readable.
- **Alternatives**: a bare profile id (way lost); a new column (schema change, out of proportion); counting both ways together
  (breaks MG-4735's local count and stops paid sends because of free local ones).

## R4. Refusal codes and words
- **Decision**: new codes `ws.budget.song_exceeded`, `ws.budget.song_cost_unknown` and `ws.budget.song_count_unknown` (the kept
  moment can't be read or written, or the clock is behind a start decided by time); PersistentBudgetProvider maps them to
  `budget.persistent_refused` (LimitExceeded) and passes the sentence without the "workspace provider budget:" prefix. The sentence
  follows limitReachedText: "it could go past your request limit of 2 (this song used 2 in its studio windows so far, this request
  up to 1); nothing was sent. The limit is set in AI settings (Provider parameters)". With a renewal: "since the renewal of
  <yyyy-MM-dd HH:mm> UTC" in place of "so far". (Superseded: since rulings 480 and 481 the sentence says "since <time> UTC",
  "since you started a new count on <time> UTC" or "since the renewal of <time> UTC", and ends with the way out, "raise it there,
  or choose Start a new count beside it to count this song again from 0"; every sentence is in the contract and the words file.)
- A song open read-only in a window: `budget.song_read_only` from the budget layer, before anything is held (ruling 483).
- **Rationale**: existing callers that branch on ws.budget.exceeded (batch, handoff) are not affected; the person reads the same
  shape of sentence as MG-4735's.

## R5. Unreadable ledger
- **Decision**: any error while reading budgets, attempts or events is returned by reserve(); the decorator already turns it into
  `budget.persistent_unavailable` ("nothing was sent"). No catch that counts zero.
- **Plant**: a patch that turns a failed read into an empty list must turn the unreadable-ledger test red.

## R6. MG-4735's resumeInNewWindow
- **Decision**: the span is bound only for a destination paid per request (the factory's paidDestination, MG-4379), so a model on
  this computer goes as before (FR-008). MG-4735's tests send to Claude at 127.0.0.1, which is not paid per request: their
  codes, numbers and counts stay as they are. (Corrected after the outside reading of 12-28: MG-4735's words changed with
  wording A43, "since this window opened or since its newest new count", and lost the advice to open the studio again, FR-012;
  resumeInNewWindow's expected sentence changed with them.) This feature's window tests use
  a paid address (the MOCK still answers).
- **Alternatives**: binding the span for every destination (would change MG-4735's passed tests, and hold back free local requests
  when an earlier row can't be read, against US2 AS3).

## R7. Known limits (not built)
- Songs without a workspace (no stored ledger): the window's own count only. Follow-up proposed.
- Provider studio test batches keep their own books, not the song's ledger (Start a new count starts the finished ones again in
  the window's count, ruling 485).
- A copied song folder counts on its own from what it carried; a restored older backup lacks the later requests (finding 4).
- No renewal action in the studio. Follow-up proposed.
