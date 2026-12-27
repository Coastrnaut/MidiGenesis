# Feature Specification: MG-1362 Show assumed model limits and the model's retirement date

**Feature Branch**: `feat/spec-ahead-3` (spec ahead; build branch chosen by the lead)
**Created**: 2026-12-22
**Status**: Draft
**Ledger**: MG-1362 (CAP-0076, R7-G018 privacy/provider). Extends passed MG-588 (automatic provider parameters, rule 8)
and MG-2577 (limits view). Input: "AC-1 mark model limit assumed unknown family: limits shown labelled assumed, not
measured. AC-2 show model retirement date provider metadata: changed retirement date shown; songs and revisions
unchanged."

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: How long does the screen say the retirement date changed? → A: Until a later refresh gives the same date again; the previous date is kept with the saved metadata, not in any project (recommended, lead default under the autonomy rule).
- Q: How is the date shown? → A: As the calendar date of the provider's value in UTC (YYYY-MM-DD), with the model's state next to it (active, deprecated, retired); the time of day is not shown.
- Q: Is the provider's deprecation time shown too? → A: No; only the state and the scheduled retirement date. The deprecation time is out of scope.
- Q: Where else does the "assumed" label appear? → A: Only on the parameters screen; run records, audit records and exports keep their current fields (the core limits view of MG-2577 already says unknown with the working assumption).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A limit nobody stated is shown as assumed (Priority: P1)

A person connects a model whose family MidiGenesis does not know and whose provider list gives no context window or
output maximum. The provider parameters screen shows the values MidiGenesis works with, each plainly labelled
"assumed", so the person never reads a fallback number as the model's real limit.

**Why this priority**: a fallback number shown without a label looks like a fact about the model and leads the person to
plan songs against a limit the model may not have.

**Independent Test**: open the parameters screen for a planted model list entry with an unknown family name and no
limits; both limit rows read "assumed" with the working value and where it came from; a listed limit reads as the
provider's.

**Acceptance Scenarios**:

1. **Given** an unknown family with no listed limits, **When** the screen opens, **Then** the context window and the
   model output maximum are each labelled assumed, with the working value and its source (MidiGenesis default).
2. **Given** a model whose list entry states both limits, **When** the screen opens, **Then** neither limit is labelled
   assumed and both name the provider as the source.
3. **Given** the person set their own context window, **When** the screen opens, **Then** that row is labelled "your
   setting", not assumed.
4. **Given** a family found only in the documented model table, **When** the screen opens, **Then** the rows are labelled
   assumed too, with the table as the source (being in the table says nothing about this model's limit).

---

### User Story 2 - The retirement date from the provider is shown, and a change is pointed out (Priority: P1)

The provider's model list states when a model is scheduled to retire. The parameters screen shows that date for the
connected model. When a later refresh of the list gives a different date, the screen says the date changed and shows
both dates. Nothing in any song or revision changes.

**Why this priority**: a person planning an album on a model needs to know when it stops working, and a moved date is the
thing most likely to be missed.

**Independent Test**: save planted metadata with one retirement date, then refresh with a list entry giving another; the
screen shows the new date and the old one as changed; a planted project's songs and revisions are byte-identical before
and after.

**Acceptance Scenarios**:

1. **Given** a list entry with a scheduled retirement date, **When** the screen opens, **Then** it shows "Retires on
   <date>" for that model.
2. **Given** a stored date and a refreshed entry with a different date, **When** the screen opens after the refresh,
   **Then** it shows the new date and "changed from <old date>".
3. **Given** an entry with no scheduled date, **When** the screen opens, **Then** it shows "No retirement date stated by
   the provider".
4. **Given** a refresh that changes the date, **When** the refresh is saved, **Then** the songs and revisions of open and
   stored projects are unchanged.
5. **Given** a local model, **When** the screen opens, **Then** it shows "No retirement date stated by the local server".

### Edge Cases

- A list entry with a date that cannot be read is shown as "not stated" and never as a guessed date.
- A model already listed as retired keeps the existing refusal of MG-587 (it is never chosen); the screen shows its
  state as retired when it is the stored model.
- A stored settings snapshot written before this feature has no date: it reads back unchanged and the screen shows "not
  stated" until the next refresh, which never contacts the provider by itself.
- A refresh that connects another model shows no change note: the previous date belongs to one model only.
- A date earlier than today on a model that is not retired is shown as given, with "retirement overdue" (the provider's
  state field, not the date, says whether it retired).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The parameters screen MUST label a context window or model output maximum "assumed" whenever neither the
  provider nor the person stated it, showing the working value and its source.
- **FR-002**: A limit stated by the provider MUST be shown with the provider as source and no "assumed" label; a limit set
  by the person MUST be labelled as their setting.
- **FR-003**: The model's scheduled retirement date MUST be read from the provider's model list when the list gives one,
  kept with the saved model metadata and shown on the parameters screen.
- **FR-004**: When a refresh gives a retirement date different from the stored one, the screen MUST show the new date and
  the previous one as changed, until a later refresh gives the same date again. The date is shown as its UTC calendar
  date (YYYY-MM-DD) with the model's state; the deprecation time is not shown.
- **FR-005**: No date MUST be shown when the provider states none, or when the given value cannot be read; the screen
  says it is not stated.
- **FR-006**: Saving metadata with a retirement date MUST NOT change any song, revision or project; the date lives only
  in the provider settings.
- **FR-007**: Settings and records written before this feature MUST read back unchanged; a missing date takes the "not
  stated" route.
- **FR-008**: Nothing in this feature contacts a provider: the screen reads the saved metadata; the date arrives only with
  the person's own connect or refresh.
- **FR-009**: Tests MUST use planted model lists and a scripted stand-in only; stand-ins never count as real models.
- **FR-010**: The "assumed" label appears only on the parameters screen; run records, audit records and exports keep
  their current fields.
- **FR-011**: The retirement row and the assumed labels MUST have accessible names and descriptions like the other
  rows of the screen, and the word "assumed" MUST be in the text, not only in a colour or icon.

### Key Entities

- **Limit label**: for each of the two model limits, one of provider, your setting, assumed, with the working value and
  its source.
- **Retirement information**: the scheduled date as the provider gives it (or not stated), the previous stored date when
  it changed, and the model's state (active, deprecated, retired).

## Success Criteria *(mandatory)*

- **SC-001**: For a planted unknown-family model with no listed limits, both limit rows are labelled assumed (2 of 2);
  for a fully listed model, 0 of 2.
- **SC-002**: For a planted change of retirement date, the screen shows both the new and the previous date.
- **SC-003**: After that change, a planted project's songs and revisions are byte-identical to before (0 changed bytes).
- **SC-004**: A settings snapshot saved before this feature reads back with the same values and no date.
- **SC-005**: Zero outbound connections and zero provider requests in every test.

## Assumptions

- The parameters screen is the MG-588 Advanced provider parameters panel; showing values there is a studio-window part
  and gets its own split.
- The provider's model list states the scheduled retirement date (the official model list reference gives a scheduled
  retirement date that may be revised, and a separate state field that says whether the model retired).
- Local servers state no retirement date.
