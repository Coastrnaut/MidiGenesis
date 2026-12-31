# Feature Specification: Billed spend shown apart from booked reservations (MG-1314)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1314-mg-1314-privacy-provider-spend-ledger-musician-present`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1314 (CAP-0028; unit R-IDEA-31212; nearest MG-463, MG-1128, MG-1134, MG-468, MG-509), actor musician,
artifact spend ledger, started under owner decisions 311 and 323. AC-1: show billed spend apart from the booked
reservation: billed and booked worst-case amounts shown separately. Test
`backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser`; planted failure: the screen shows one combined spent figure.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which words does the musician see for the two amounts? → A: "billed (from reported usage)" and "booked worst
  case (held at reservation)"; the existing note that the provider's own bill is not known here stays.
- Q: Is the existing combined figure removed? → A: No; it stays, labelled "total counted", and is always shown
  together with the two separate amounts, never on its own (older readers keep their field).
- Q: At which level is the split shown? → A: Per budget session (the totals of each display); per-role cap rows and
  per-provider share rows keep their current figures (a finer split is out of scope).
- Q: Does the split need a new command or tool? → A: No; it is added to the existing read-only budget read-out and
  views (no new command, so the interface index is unchanged; any tool that mirrors the read-out gets the same fields).
- Q: Where is a failed-after-send attempt with reported usage counted? → A: Billed, at its reported cost; with no
  reported usage it is booked at its reservation (the MG-485 charge rule decides, this feature only labels it).

## Background

The studio's spend ledger (MG-485) charges every attempt in one of two ways: an attempt that finished with usage
reported by the provider is charged at the cost of that reported usage (priced from the musician's prices), and every
other attempt that may have been sent (still open, uncertain after a crash or timeout, or settled without reported
usage) is charged at its worst-case reservation. The musician's spend displays (the cost and token view of MG-463, the
budget read-out of the studio command line, and the cost line of the AI activity summary) add both kinds into one
"cost" figure. A musician who sees "2.40 USD" cannot tell whether 2.40 USD was really used or whether most of it is a
worst-case hold that may never be billed.

### Session 2026-12-30

The sentences of research's outside read of 2026-12-25 (ledger notes, group POO), checked against main.

- Q: What does the totals text say? → A: "answered: about X USD by your prices (n requests); set aside for requests without a known cost: up to Y USD (m requests); together Z USD for this song since this window opened". (FR-004)
- Q: Is "since this window opened" true for every period that is shown? → A: No. The cost tab can show an older period, and the AI activity shows the newest recorded one. Every window has its own budget period (MG-833), so the words are
  used only for the period of the window that shows them; for any other period the text ends with "for this song in this budget period".
- Q: How are requests without a price to a local server shown? → A: Research: "Requests to a server on this computer or network are named apart, without a price unless the person set one." The stored row says only that the server is local or
  compatible, and a compatible server may be on the internet, so the words are "n requests to a local or compatible model server with no price set". They are no gap in the two amounts and don't make them a lower bound.
- Q: What does the field `billed` promise? → A: "The field billed keeps its name; its description says 'reported tokens times your prices, not the provider's bill'." (FR-005)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what was billed and what is only booked (Priority: P1)

A musician has used AI roles in a song. Some requests finished with reported usage, one is still running, and one timed
out with no answer. The musician opens the cost view and reads two separate amounts: the billed spend (from usage the
provider reported) and the booked worst case (amounts held at their reservation because no usage is known). Each
amount names how many attempts it covers. A combined total may also be shown, but never on its own.

**Why this priority**: AC-1; one combined figure hides how much of the spend is a worst-case hold.

**Independent Test**: a planted ledger with completed attempts with reported usage, an open reservation, an uncertain
attempt and a completed attempt without reported usage; every display shows the billed and booked amounts separately,
and each equals an independent sum over the planted rows.

**Acceptance Scenarios**:

1. **Given** two completed attempts with reported usage costing 0.30 and 0.20 USD and one open reservation of
   1.00 USD, **When** the cost view is read, **Then** it shows billed 0.50 USD (2 attempts) and booked worst case
   1.00 USD (1 attempt) as two separate amounts.
2. **Given** an uncertain attempt reserved at 0.80 USD and a completed attempt whose usage was not reported, reserved
   at 0.40 USD, **When** the view is read, **Then** both are counted in the booked worst case (1.20 USD, 2 attempts) and
   neither in the billed amount.
3. **Given** the same ledger, **When** the studio command line budget read-out and the AI activity summary are read,
   **Then** each shows the same billed and booked amounts as the cost view.
4. **Given** a display that shows only one combined spent figure (the planted failure), **When** the test runs,
   **Then** it fails.

---

### User Story 2 - Unknown amounts stay visible in their own group (Priority: P2)

Some attempts have no known cost (no price set for the model). The musician sees, for each of the two amounts, how
many attempts have an unknown cost, so an amount with unknown parts reads as a lower bound and never as complete.

**Why this priority**: keeps MG-463's rule that unknown is never shown as zero, now per group.

**Independent Test**: a planted ledger with one billed attempt of unknown cost and one booked attempt of unknown
reservation cost; each group reports its own unknown count and is marked a lower bound.

**Acceptance Scenarios**:

1. **Given** a completed attempt with reported tokens but no price (so neither a reported nor a reserved cost), **When** the view is read, **Then** it is counted
   as billed with unknown cost, and the billed amount is marked a lower bound.
2. **Given** an open reservation with unknown worst-case cost, **When** the view is read, **Then** the booked amount is
   marked a lower bound and the billed amount is not.

### Edge Cases

- No attempts: both amounts are zero with zero attempts; no lower-bound note.
- Released attempts (failed before sending, cancelled before sending) count in neither group (they cost nothing).
- Cancelled after sending: charged at its reservation, so it is booked.
- Failed after sending with reported usage: billed at its reported cost; without reported usage: booked.
- An attempt that used more than it reserved (overrun) is billed at its reported cost, as today.
- A session written before this feature: the same rows give the split; no stored field is added, so older workspaces
  show the split without migration (the old route keeps the same combined totals).
- Mock-provider attempts are counted like any other attempt in their group and keep the mock label where the display
  already shows one; mock usage is never presented as a real model's bill.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The spend ledger MUST classify every attempt into exactly one of: billed (settled with usage reported by
  the provider and charged at that usage's cost, or with no cost known at all), booked (charged at its worst-case reservation: reserved, dispatched, uncertain, cancelled after
  sending, settled without reported usage, or settled with reported tokens but no reported cost while a reservation
  cost exists) or released (no charge), using the same rule that decides the attempt's charge.
- **FR-002**: For each of billed and booked, the ledger MUST report the attempt count, the known cost in integer
  micro-units of the budget's currency, and the count of attempts with unknown cost.
- **FR-003**: Billed known cost plus booked known cost MUST equal the existing combined known cost, and billed plus
  booked unknown counts MUST equal the existing unknown count, for every session (no attempt lost or counted twice).
- **FR-004**: The cost and token view totals text MUST state the billed amount ("answered: about X USD by your prices (n requests)") and
  the booked worst-case amount ("set aside for requests without a known cost: up to Y USD (m requests)") separately,
  mark a group with unknown costs as a lower bound, name requests to a local or compatible model server without a price
  apart, and show the sum only beside them ("together Z USD for this song since this window opened", or "in this budget
  period" for a period of another window).
- **FR-005**: The studio command line budget read-out MUST add the billed and booked amounts and counts to each
  session's usage, keeping every existing field and value unchanged for older readers. The description of `billed` says
  "reported tokens times your prices, not the provider's bill".
- **FR-006**: The AI activity cost summary MUST carry the billed and booked amounts and counts beside its existing
  combined figure.
- **FR-007**: Reading any of these displays MUST be read-only: no reservation, send, retry, resend, provider switch or
  key switch happens. The spend rules stay as they are: every paid call is reserved before it is sent (MG-485), an
  uncertain or refused call is never resent automatically, and there is no silent switch of provider or key.
- **FR-008**: No new stored field is added; the split is derived from stored attempt rows, so workspaces written before
  this feature show it and keep their existing totals (the old route).
- **FR-009**: The displays MUST NOT show prompts, responses, credentials, account e-mail or paths; tests use planted
  ledgers and mock attempts only and make zero outbound connections.
- **FR-010**: The split is per budget session; per-role cap rows and per-provider share rows keep their current
  figures.

### Key Entities

- **Billed group**: attempts settled with provider-reported usage whose charge is that usage's cost (or whose cost is
  not known at all); amount = sum of their reported-usage costs. A settled attempt with reported tokens but no reported
  cost is charged at its reservation by the existing rule, so it is booked.
- **Booked group**: attempts charged at their reservation; amount = sum of their worst-case reservation costs.
- **Spend split**: per session, the two groups with attempt count, known cost and unknown-cost count each.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted ledger covering every attempt state, the billed and booked amounts equal an independent sum
  over the planted rows in 100% of cases, in all three displays.
- **SC-002**: Every attempt of a planted session is in exactly one of billed, booked or released (0 missing,
  0 duplicated), and billed plus booked equals the existing combined figure.
- **SC-003**: A display showing only one combined spent figure fails the test (planted failure detected).
- **SC-004**: All existing cost-view, budget read-out and activity tests pass with their existing fields unchanged.

## Traceability

- AC-1 → User Story 1, FR-001..FR-006, SC-001, SC-003. Unknown-cost rule → User Story 2, FR-002, FR-004.
  Old route and safety → FR-007..FR-009, SC-004. Scope → FR-010.

## Assumptions

- "Billed" means the cost of provider-reported usage at the musician's prices; the provider's real invoice is not
  known locally (MG-463 says so in the view), and the wording keeps that note.
- "Booked worst case" means the reservation charge MG-485 already counts; this feature does not change any charge.
- The studio window's cost panel shows the text from the core view; any layout change of the panel (separate columns or
  widgets) is a GUI split for the studio window slot and is not part of this feature.
- Song kinds: every song whose workspace holds budget sessions (a project directory, or a classic .mgproj opened through
  the workspace service) shows the split, because it is derived from the same ledger rows. The feature is read-only and
  involves no track, chord, note or region lock (the classic .mgproj region-lock gap closed by MG-3928 does not apply).
