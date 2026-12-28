# Feature Specification: The person's spending limits reach the song's stored spending, so a restart never makes room for more money

**Feature Branch**: `feat/mg-4650-limits-reach-stored-period`
**Created**: 2026-12-28
**Status**: Draft
**Ledger id**: MG-4650 (gap row MG-485, money)
**Input**: "The person's spending limits reach the stored spend period check, so a restart of the studio never makes room for more
money." Built on feat/mg-5239-paid-client 69dca78e4a (MG-5239/5268 change the spending code; this feature builds on that tip).

## Background (read at 69dca78e4a)

- Every studio window opens its own budget period in the song's provider ledger, named "studio <start time> <12 hex>"
  (src/gui/mainwindow.cpp:162), so two windows never mix their rows (MG-833).
- That period is opened with record-only limits (mainwindow.cpp:276-293): it keeps what was reserved and spent, but refuses nothing.
- The person's limits (requests, tokens, cost: Provider studio "Cost and budget" and AI settings "Provider parameters", MG-4735)
  are checked only by the window's own count in memory. It holds for every paid page of one window (MG-4735), and starts at zero
  when the studio starts again.
- So after a restart the person's limits allow the same amount again, although the song's ledger already holds what earlier
  windows spent. The guide promises the opposite: "Restarting the app or switching provider does not reset it; only an explicit
  renewal opens a new period" (docs/guides/ai-composer.md:276-277).
- Attempts and audit rows name the provider kind ("claude", "local_compatible"), not the provider profile id of MG-483
  (mainwindow.cpp:291, :338).

## Clarifications

### Session 2026-12-28

Autonomous run (CLAUDE.md "never stop a run to ask"): each answer is the recommended option, the conservative one for money,
recorded as a reversible lead decision. Six answers: the sixth (songs without a workspace) was asked for in the brief.

- Q: Which stored periods of the song count against the person's limits? → A: every studio period of the song (labels that
  start with "studio ", in both the old "studio <second>Z" form and the current "studio <time> <12 hex>" form). Periods of other
  ways in (a CLI batch campaign, `studio provider`) keep their own limits and don't count here.
- Q: From when does the count start? → A: (superseded the same day, see the next answer) from the newest renewal
  (`budget.renewed`) of a studio period; with no renewal, every studio period of the song counts.
- Q: What does a song with weeks of paid requests behind it meet on its first request after the update? (coordinator, 03:00) →
  A: with the answer above, its whole history: Claude's limits are on by default (50 requests and 2,000,000 tokens, shown on AI
  settings "Provider parameters" as "per session", source Default), the studio never renews, so such a song would be refused at
  once and the refusal names no way out but raising the limit. Rule adopted instead (the gentlest true one, reversible lead
  decision): the count starts at the newest of (a) the song's newest renewal, (b) the moment the limits that hold for this way
  were last set or changed, on either page. The moment is kept in the person's settings with the limits it belongs to; limits
  with no moment kept (every install before this feature, and the defaults) get the moment this studio first checks them, so
  nothing from before the update ever counts. Changing a limit starts a new count, and the refusal says so (FR-015).
  Reservations still open count whenever they were made. (Part (b) and "changing a limit starts a new count" replaced by ruling
  481, next answer.)
- Q: Does changing, saving or re-saving a limit start a new count? (coordinator's ruling 481, from the PM: someone who used 4 USD
  and lowered the limit from 10 to 5 would get 5 fresh dollars) → A: never, up or down. The count starts at the newest of (a) the
  song's newest renewal (MG-494), (b) the song's newest "Start a new count", pressed by the person on either page and stored in
  the song, and (c) the moment this studio first checked the person's limits for this way, kept beside the person's settings
  (written once when missing; never moved by changing, saving or re-saving a limit). Raising a limit gives room by itself;
  lowering it or saving the same one gives none. A limit set for the first time where none was counts from the same kept moment,
  not from the change: what the song spent since this update counts against it, which is the money rule (reversible lead
  decision; it can surprise a person who sets a first limit after spending, and the refusal then names Start a new count).
  "Start a new count" stands beside the limits on both pages, says before it acts what it does, and acts on the song open in
  that window only, once; it also starts the window's own count again (otherwise that window's count would refuse at once).
  Offering the button inside the refusal itself is a later item (MG-5281); the refusal names the page and the button.
- Q: How does the person get room again when the song's total has reached a limit? → A: by raising the limit where it was set
  (the refusal names the page: Provider studio "Cost and budget" or AI settings "Provider parameters", as MG-4735 names it). The
  studio has no renewal action today; one is proposed as a follow-up id (new words and a confirmation), not built here.
- Q: Which limits are checked against the song's total? → A: the same ones the window checks today: the stricter of the two pages
  for requests, total tokens (input plus output) and cost (MG-4735). The window's own count stays as it is; a request must pass both.
- Q: Which profile id does a row name? → A: the MG-483 id of the provider the send goes to, derived from its kind, address and
  model by the MG-483 rule (the same id the profile list holds); when it can't be derived (no model, an address that isn't valid),
  the provider kind as today, and nothing is refused for that.
- Q: What about songs without a workspace (no stored ledger)? → A: out of scope, named as a known limit: their sends are still held
  by the window's own count, and a restart starts that count again. A follow-up id is proposed for a small spend record in the
  app's data folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A restart doesn't reset the person's limits (Priority: P1)

The person set a cost limit of 2.00 and a request limit of 10. Earlier studio windows of the same song spent 1.80 and 9 requests.
They close the studio and open the song again. The next paid request that would cross either limit is not sent, and the person is
told which limit stopped it and where to change or renew it.

**Why this priority**: it is the money rule: a restart never makes room for more money.

**Independent Test**: a song whose ledger holds periods of two earlier windows (planted rows, no provider); a new window with the
person's limits; a request that fits the window's own count but not the song's total is refused before anything is sent, with the
stand-in provider counting 0 requests.

**Acceptance Scenarios**:

1. **Given** earlier windows of the song spent less than the person's limits, **When** a new window sends a request whose
   reservation still fits, **Then** it is sent as today and its period keeps its own rows.
2. **Given** earlier windows of the song spent so much that the reservation of the next request would cross a limit of the person,
   **When** a new window is asked to send it, **Then** nothing is sent, nothing is reserved, and the person sees which limit
   (requests, tokens or cost), what was spent since the last renewal, and where to change the limit or renew the period.
3. **Given** two windows of the same song are open, **When** both send, **Then** each request is checked against everything
   reserved and spent in both windows' periods since the last renewal, so together they never cross the limit.
4. **Given** a renewal (MG-494, `budget.renewed`) of a studio period is stored after the earlier windows, **When** a new window
   sends, **Then** only what was reserved and spent since that renewal counts, plus reservations still open from before it.

---

### User Story 2 - A ledger that can't be read is never counted as zero (Priority: P1)

**Why this priority**: an unreadable record must never make room for money.

**Independent Test**: the song's ledger can't be read (the store refuses the read); a paid request is refused before anything
is sent, with its reason; the stand-in counts 0 requests.

**Acceptance Scenarios**:

1. **Given** the song's stored spending can't be read, **When** a paid request is asked for, **Then** nothing is sent and the
   person is told that the spending of this song can't be read, so nothing paid is sent until it can.
2. **Given** a window that sent one request, **When** the ledger becomes unreadable before its next paid request, **Then** that
   request is not sent and the reason is told, as in scenario 1.
3. **Given** a request that costs nothing (a local model on this computer, or a stand-in), **When** the ledger can't be read,
   **Then** it goes as today; only requests that can cost money are held back.

---

### User Story 3 - The record names the provider profile (Priority: P2)

**Why this priority**: AC-2 of the ledger; the record must say which configured profile spent the money.

**Independent Test**: one send through a profile; its attempt and audit rows name that profile's id.

**Acceptance Scenarios**:

1. **Given** the person sends through a provider profile (MG-483), **When** its attempt and audit rows are written, **Then** both
   name the profile id; the provider kind stays where it is today.
2. **Given** no profile id is known for the send, **When** the rows are written, **Then** they name the provider kind as today and
   nothing is refused for that.

### Edge Cases

- Periods written before this feature ("studio <second>Z" and "studio <time> <12 hex>") count as the song's studio periods.
- A period whose rows can't all be read counts as unreadable (story 2), never as partly zero.
- Reservations still open (sent, no answer yet) count at their reservation, as the ledger counts them today.
- A song with weeks of paid requests before the update: none of them count; its first request after the update goes (FR-014).
- The person's settings lose the kept moment (file deleted or reset): the moment is taken again when the studio next checks, so
  that one act makes room; named as a known limit. A kept moment that can't be read is unreadable (story 2), never "now".
- An attempt whose cost is unknown counts as the ledger counts it today (never as zero); a cost limit that can't be judged refuses.
- The person raises or lowers a limit, or saves the same one again: the next request is checked against the new limit and the
  same stored total; no change of a limit starts a new count (ruling 481). Raising one gives room by itself.
- A limit set for the first time where none was: the count runs from the kept moment (c), not from the change (FR-014).
- "Start a new count" with no song that has a stored record open in that window: nothing changes and the page says so.
- The clock is behind a kept moment or the song's newest Start a new count: refused, never room (ruling 480 point 4).
- A song without a workspace has no stored ledger: known limit (Clarifications); the window's own count still holds.
- A read-only window sends nothing paid already; nothing changes there.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a paid request is reserved, the person's limits (requests, total tokens, cost; the stricter of the two pages,
  MG-4735) MUST be checked against everything reserved and spent in all studio periods of the song since the newest renewal of a
  studio period (all of them when there is none), plus reservations still open, plus the request's own reservation.
- **FR-002**: A request that would cross a limit MUST NOT be reserved or sent; the person MUST be told which limit, what this song
  has used of it since the count started and the page where that limit is set.
- **FR-003**: Each window MUST keep its own period for its rows (MG-833); only the check spans the periods.
- **FR-004**: When the song's stored spending can't be read (a store error, a damaged row, a period that can't be summed), a
  request that can cost money MUST NOT be sent, and the person MUST be told why. It MUST never be counted as zero.
- **FR-005**: The check and the reservation MUST be one step, so that two windows of one song can't both pass the check with
  room for only one of them.
- **FR-006**: Only an explicit renewal (MG-494) or the person's own "Start a new count" for the song (FR-016) MAY start the count
  again; a restart, a new window, a provider switch, or changing, saving or re-saving a limit MUST NOT.
- **FR-007**: Attempt and audit rows MUST name the provider kind and the MG-483 profile id of the provider the send goes to, as
  "<kind>:<profile id>", when the id can be derived; otherwise the provider kind alone, as today.
- **FR-008**: Nothing in this feature sends, resends or settles a request by itself; requests that cost nothing are unchanged.
- **FR-010**: The song's total MUST be counted per way, as the window's own count is (MG-4735): requests to Claude count against
  the Claude limits, requests to a local model against the local model's limits. Rows written before this feature (which name only
  the provider kind) count for their kind.
- **FR-011**: A reservation made ahead of an explicit send (MG-494) MUST meet the same check when it is made.
- **FR-012**: No sentence a person sees may advise opening the studio again to start a new count.
- **FR-013**: The song's total MUST be checked only for a destination that is paid per request (FR-008). MG-4735's window tests,
  which send to Claude at this computer's address (not paid per request), therefore keep their expectations, resumeInNewWindow
  included; this feature's own window tests use a paid address.
- **FR-014**: The song's total MUST count only attempts created at or after the newest of (a) the song's newest renewal, (b) the
  song's newest Start a new count (FR-016), and (c) the moment this studio first checked the person's limits for this way, kept
  beside the person's settings; a missing kept moment is written at that check (so history before the update never counts, and
  a deleted file makes room once), and no change of a limit moves it (ruling 481). A kept moment that can't be read, or a clock
  behind (b) or (c), MUST refuse with its cause and reserve nothing; open reservations count whenever made (FR-004).
- **FR-015**: Every refusal by the song's total MUST name the way out: the page where the limit that refused is set, that raising
  it there gives room, or the button Start a new count beside it, in the words of that control.
- **FR-016**: Both pages (Provider studio "Cost and budget", AI settings "Provider parameters") MUST show "Start a new count"
  beside the limits, with the sentence of what it does shown before it is pressed. Pressing it MUST store one restart of the count
  in the song open in that window (a person's act, recorded in the song's ledger) and start that window's own count again; another
  song's count MUST NOT change. With no song that has a stored record open, nothing changes and the page says so. Opening or
  closing a page MUST NOT start anything.
- **FR-009**: Every new sentence a person sees MUST be listed in C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md (when shown,
  words, what it said before) before it joins.

### Key Entities

- **Studio period**: a session budget of the song's provider ledger opened by one studio window; holds that window's attempts.
- **Renewal**: the person's explicit opening of a new period (MG-494, `budget.renewed`); the point from which spending counts.
- **New count of the song**: the person's Start a new count, stored in the song's ledger as an event of the window's period;
  like a renewal it only moves the start of the song's count, and only for that song.
- **Kept first-check moment**: per way (Claude, local model), beside the person's settings; written once, never moved by a
  change of a limit.
- **Song total since renewal**: the sum of requests, tokens and cost of all studio periods of the song after the last renewal,
  counted by the ledger's own rule (open reservations at their reservation, unknown costs never as zero).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With earlier windows' spending planted so that one more request would cross a limit, 0 of 1 such requests is sent
  after a restart, for each of the three limits (requests, tokens, cost).
- **SC-002**: With the stored spending unreadable, 0 paid requests are sent and the reason is shown, in 1 of 1 attempts.
- **SC-003**: Two windows of one song, each asking for one request at the same moment with room for exactly one, never reserve two:
  0 of 20 runs end with more reserved than the limit allows.
- **SC-004**: 1 of 1 attempt row and 1 of 1 audit row of a send through a profile name its profile id.
- **SC-005**: Each behaviour requirement (FR-001..FR-008, FR-010..FR-012) has a planted fault that its own test turns red
  (record-only limits among them); FR-009 and FR-013 are checked by reading.
- **SC-006**: With 1,000 earlier studio periods planted, one reservation still takes under one second.

## Assumptions

- Built on feat/mg-5239-paid-client 69dca78e4a; MG-5239/5268 change the booking of answers, not where limits are checked.
- The ledger's admission rule (MG-485, MG-1319) already counts open reservations and unknown costs safely; this feature feeds it
  the person's limits and the song's total instead of a single window's period.
- Songs without a workspace: known limit, follow-up proposed (Clarifications).
- A renewal action in the studio: follow-up proposed (Clarifications); renewals already stored (MG-494) are honoured.
