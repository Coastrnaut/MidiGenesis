# Research: MG-4650

## R1. Where the check runs
- **Decision**: inside ProviderBudgetLedger::reserve() (and check()), in the same write transaction, after the existing admission.
- **Rationale**: FR-005 needs check and reservation in one step; the ledger already reads and writes in one transaction, so two
  windows of one song are serialised by the store.
- **Alternatives**: a window-side pre-check with a read (two windows could both pass); a second "song" session budget that all
  windows share (would mix rows of two windows into one period and break MG-833).

## R2. Which rows count
- **Decision**: session budgets whose label starts with "studio " (both stored forms); their attempts created after the newest
  `budget.renewed` event whose subject is one of those budgets; attempts still open (reserved, dispatched) whatever their time;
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
- **Decision**: new codes `ws.budget.song_exceeded` and `ws.budget.song_cost_unknown`; PersistentBudgetProvider maps both to
  `budget.persistent_refused` (LimitExceeded) and passes the sentence without the "workspace provider budget:" prefix. The sentence
  follows limitReachedText: "it could go past your request limit of 2 (this song used 2 in its studio windows so far, this request
  up to 1); nothing was sent. The limit is set in AI settings (Provider parameters)". With a renewal: "since the renewal of
  <yyyy-MM-dd HH:mm> UTC" in place of "so far".
- **Rationale**: existing callers that branch on ws.budget.exceeded (batch, handoff) are not affected; the person reads the same
  shape of sentence as MG-4735's.

## R5. Unreadable ledger
- **Decision**: any error while reading budgets, attempts or events is returned by reserve(); the decorator already turns it into
  `budget.persistent_unavailable` ("nothing was sent"). No catch that counts zero.
- **Plant**: a patch that turns a failed read into an empty list must turn the unreadable-ledger test red.

## R6. MG-4735's resumeInNewWindow
- **Decision**: that test asserts that a new window counts from zero ("used 2 since this window opened"), which is the fault this
  feature closes. Its expectations change in this feature: the new window's first request is refused by the song total, and the
  sentence names the song's total. Recorded as a change of a passed feature's test, named in the commit and in converge.

## R7. Known limits (not built)
- Songs without a workspace (no stored ledger): the window's own count only. Follow-up proposed.
- Provider studio test batches keep their own books, not the song's ledger.
- No renewal action in the studio. Follow-up proposed.
