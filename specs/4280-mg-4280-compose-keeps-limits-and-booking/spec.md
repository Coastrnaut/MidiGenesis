# Feature Specification: Generate > Compose keeps the person's limits and is entered in the song's cost record

**Feature Branch**: `fix/mg-4280-4281-cost`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4280 (reserved; research point A8 of group R63). Generate > Compose with Claude and with a local model builds
its request without the token, cost and request limits the person set in the Provider studio, and enters nothing in the
song's cost record. The composer session and the Create page do both. A person who set a limit can therefore spend past it
with Compose, and the song's cost record shows less than was spent.

## Clarifications

### Session 2026-12-23 (documented defaults; nobody was asked)

- Q: Does a limit count one Compose, or all of them since the studio was opened? → A: All of them, per way. The Provider
  studio calls them session limits and keeps its own totals the same way; counted per Compose, a request limit of 1 would
  never stop anything (FR-002).
- Q: What happens to the song when a limit stops the plan request? → A: The song is made offline and the notice says so.
  This is what Compose does for every other failed plan (MG-4051), and an announced offline song costs nothing (FR-006).
- Q: Do two Compose jobs share one rest of a limit? → A: They plan one at a time, so the second sees what the first used
  (Edge Cases).
- Q: Does a changed limit start the count again? → A: No. Otherwise raising a limit by one would give the whole amount
  again.
- Q: Is something entered when no song workspace is open? → A: No, there is no record to enter it in; the other studio
  requests do the same. The limits hold all the same (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My limits hold for Generate > Compose (Priority: P1)

The person sets a request, token or cost limit in the Provider studio. They use Generate > Compose with a model. A request
that could cross a limit is never sent. The song is made with the offline planner, and the notice says that the limit
stopped the request and that nothing was sent.

**Why this priority**: a limit that one page ignores is no limit; the person pays for it.

**Independent Test**: the studio window offscreen, Generate > Compose through its dialog, a scripted MOCK model behind the
window's real provider chain; the MOCK counts the requests that reach it.

**Acceptance Scenarios**:

1. **Given** a token limit smaller than one plan request needs, **When** the person composes with Claude or with the local
   model, **Then** no request reaches the model, the song is made offline, and one notice names the token limit and says
   that nothing was sent.
2. **Given** a cost limit smaller than one plan request can cost at the person's prices, **When** the person composes,
   **Then** no request reaches the model and the notice names the cost limit.
3. **Given** a request limit of 1, **When** the person composes twice in the same studio window, **Then** the first plan
   request reaches the model and the second Compose sends nothing.
4. **Given** no limit is set, **When** the person composes twice, **Then** both plan requests reach the model, as today.

---

### User Story 2 - The song's cost record shows what Compose used (Priority: P1)

The person composes with a model while a song workspace is open. The request is entered in the song's cost record at its
highest possible cost before it is sent; when the answer arrives, the entry shows the reported use. The person sees it in
"Cost and tokens".

**Why this priority**: without the entry the record is wrong, and a crash during the request leaves no trace of a request
that may have been charged.

**Independent Test**: as above, with a song workspace; the MOCK reads the song's record at the moment the request reaches
it, and the test reads it again after the answer.

**Acceptance Scenarios**:

1. **Given** an open song workspace, **When** a Compose request reaches the model, **Then** the song's record already holds
   an open entry for it.
2. **Given** the model answered and reported its use, **When** the Compose job has ended, **Then** the entry is completed
   with the reported tokens and their cost at the person's prices.
3. **Given** the entry cannot be written, **When** the person composes, **Then** nothing is sent, the song is made offline
   and the notice says that the request could not be entered in the song's cost record.

### Edge Cases

- No song workspace is open: there is no song record, so nothing is entered; the limits still hold.
- A cost limit is set but the model has no price: the cost cannot be bounded, so the request is refused (as on the other
  pages).
- The answer is not a usable plan and one repair request follows: the repair request is checked and entered as well. If a
  limit stops it, the notice says how many requests were sent.
- Two Compose jobs are started one after the other: they plan one at a time, so both cannot be let through on the same rest
  of a limit. A job cancelled while it waits sends nothing.
- A Compose that is cancelled is not replaced by an offline song, as today.
- The limit is changed between two Compose jobs: the next one uses the new limit; what was used before still counts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Generate > Compose, with Claude and with a local model, MUST check every request against the request, token
  and cost limits of the Provider studio before it is sent, with the same rule as the composer session and the Create page.
- **FR-002**: The limits MUST count what earlier Generate > Compose requests used since the studio window was opened, per
  way (Claude, local model).
- **FR-003**: A request that could cross a limit MUST NOT be sent. The studio MUST NOT ask for or assume an approval.
- **FR-004**: With an open song workspace, every Generate > Compose request MUST be entered in the song's cost record at its
  worst case before it is sent, and completed with the reported use after the answer.
- **FR-005**: A request that cannot be entered in an open song's record MUST NOT be sent.
- **FR-006**: When a limit or the record stopped the plan, the song MUST be made offline and one notice MUST say what
  stopped it in plain words, how many requests were sent for the plan, and that nothing more was sent.
- **FR-007**: A stopped or failed request MUST NOT be sent again by itself, and no other provider MUST be asked instead. The one
  repair request after an unusable answer is a new request, checked and entered like the first.
- **FR-008**: Without limits, what is sent by Generate > Compose MUST be unchanged.
- **FR-009**: The acceptance tests MUST go the person's way through the window with a MOCK behind the real provider chain,
  and MUST fail when the limits are left out and when the entry is left out (two planted faults).

### Key Entities

- **Limits**: the session request, token and cost limits of the Provider studio (0 = unlimited).
- **Song's cost record**: the entries of AI requests kept in the song workspace and shown in "Cost and tokens".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a token or cost limit below one request's worst case, 0 requests reach the model on both ways.
- **SC-002**: With a request limit of 1 and two Compose jobs, exactly 1 request reaches the model.
- **SC-003**: For each request that reaches the model, the song's record holds exactly 1 entry, already present when the
  request arrives.
- **SC-004**: A Compose stopped by a limit gives exactly 1 fallback notice, which names the limit and says nothing was sent.
- **SC-005**: Without limits, 2 of 2 Compose jobs reach the model.

## Assumptions

- "Session" is the life of the studio window, as for the Provider studio's own totals. Each page keeps its own count, as
  today; one count over all pages is a separate change.
- The two ways are counted apart, because the local model usually has no price and would otherwise block a cost limit for
  Claude.
- The limits derived from the model (Create page only) are not added: they belong to the AI song flow, not to the Provider
  studio.
- The Models panel's own limit of requests per session stays as it is, beside these limits.
- The song's record gets the same kind of entry as the other studio requests; no new kind, table or setting is needed.
- Privacy: an entry holds labels, numbers and codes only, never the prompt, the answer or a key.
