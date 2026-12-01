# Feature Specification: MG-468 Role task cards

**Feature Branch**: `468-mg-468-role-task-cards`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-468 Role task cards: Show assignment, tracks/bars, provider/model, status, budget and last result. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Cards generated from durable task records. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-467 (role catalog). Every card field comes from what the song
workspace already stores for a durable orchestration session: the task row and its recorded lifecycle moves
(MG-357/359), the task's current assignment (MG-360: role, provider profile, region and tracks, version), the request
attempts of the task with their journal links to the provider budget ledger (MG-339..341, MG-485: model label,
reservation, reported usage) and the candidates stored for the task (MG-363: note counts, candidate version and branch,
provenance with the mock flag). This feature only reads; it never assigns, starts, retries, approves or sends anything.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): recommended options taken as documented reversible defaults, not owner
approvals. No owner blocker found.

- Q: Where does the model label on a card come from when several records name one? → A: The newest provider-ledger attempt linked through the task's request journal wins; otherwise the newest non-mock stored candidate's model label; a mock candidate never supplies a model name.
- Q: Which usage numbers does the budget line sum? → A: Only attempts whose usage was reported (provider ledger when linked, else the attempt row); the others are counted as "usage unknown" with no number. Cost is shown only when at least one attempt reported a cost; amounts are integer micro-units with the ledger's currency label.
- Q: What does "allowed calls" mean on a card? → A: The task row's stored call budget; attempts are the stored request attempts of the task. No remaining-budget estimate is shown.
- Q: When the session cannot be read, what does the panel show? → A: The error code and message and no cards (none are invented from partial data).
- Q: Does the panel keep the chosen session and role filter across refreshes? → A: Yes, while they still exist; otherwise the newest session and "All roles".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One card per task with everything that matters (Priority: P1)

The musician selects a session and sees one card per task. Each card names the role and task, the assignment
(version), the region (whole song or section with bars) and tracks (or "all tracks of the region"), the provider
("offline (native algorithms)" or the opaque provider profile) and the model when one was recorded, the current status
with its symbol and the last recorded reason, the budget (allowed calls, attempts used, reserved amount, reported
usage) and the last result (candidate version and branch, exact note counts, how it was produced).

**Why this priority**: Visibility of who is doing what, where, with which provider and at what cost.

**Independent Test**: For a stored session whose tasks have known assignments, attempts and candidates, every card
field equals the stored value; changing a stored record and reloading changes the card.

**Acceptance Scenarios**:

1. **Given** a queued bass task for section "verse" bars 1-8, offline, **Then** its card says bass specialist, "verse, bars 1-8", all tracks, offline (native algorithms), no model, queued, calls 0 of 0 allowed, no stored result yet.
2. **Given** a running harmony task reassigned to a provider profile with one attempt whose usage was reported, **Then** the card names the profile, the recorded model label, assignment version 2, the reserved amount and the reported tokens.
3. **Given** a succeeded task with a stored candidate, **Then** the card names the candidate version, its branch and the exact added/removed/changed note counts.

---

### User Story 2 - Honest unknowns and mocks (Priority: P1)

An attempt whose usage was not reported is counted as "usage unknown", never estimated. A candidate produced by a mock
provider says "mock provider (protocol test, not a real model)". A provider task with no recorded model says "model
not recorded". A task that may already have sent a request says so.

**Why this priority**: Constitution V/VI: mocks are never real models; unknown values stay unknown.

**Independent Test**: Fixtures with an unknown-usage attempt, a mock candidate, an unrecorded model and a dispatch
intent each produce exactly those words; no card text contains a percentage or an estimate.

**Acceptance Scenarios**:

1. **Given** an attempt with unknown usage, **Then** the budget line says "usage unknown for 1 attempt" and no token number for it.
2. **Given** a mock-provider candidate, **Then** the card never shows a model name as if it were real.

---

### User Story 3 - Cards of one role (Priority: P2)

From the role catalog's selected role, or a role filter, the musician sees only that role's cards; "All roles" shows
every card in queue order.

**Independent Test**: Filtering by a role shows exactly that role's tasks in queue order.

### Edge Cases

- No workspace: the panel says task cards exist only for song workspace sessions.
- No durable session: says so; nothing else.
- Session cannot be read: the error is named; no cards are invented.
- A candidate record that fails verification: the card shows the error code instead of a result.
- A task with a role outside the 20 built-in roles: shown with "(unknown role)".
- Read-only workspace: same reading; nothing written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The panel MUST show exactly one card per stored task of the selected durable session, in queue order.
- **FR-002**: Each card MUST show role (title and id), task key and kind, task id, assignment version, region (whole song or section label with bars) and tracks.
- **FR-003**: Each card MUST show the provider profile ("offline (native algorithms)" or the opaque profile id) and the recorded model label, "model not recorded", "no model (offline)" or "mock provider (protocol test, not a real model)".
- **FR-004**: Each card MUST show the current state with word and symbol, the number of recorded moves, the last recorded reason and whether a request may have been sent.
- **FR-005**: Each card MUST show the budget: allowed calls, stored attempts, reserved amount with its currency label, and reported usage summed only over attempts that reported it, with the count of attempts whose usage is unknown.
- **FR-006**: Each card MUST show the last result: the newest stored candidate's version, branch, note counts, provenance and time, or "no stored result yet".
- **FR-007**: Card text MUST be generated from stored records only; no percentages, estimates or invented values.
- **FR-008**: Cards MUST be filterable by role; the role catalog selection MAY set the filter.
- **FR-009**: Reading MUST NOT write, start, queue or send anything, and MUST NOT contact any provider.
- **FR-010**: Cards MUST be keyboard navigable with accessible names and a plain-text listing; colours from theme tokens with word and symbol cues.
- **FR-011**: The panel MUST re-read on open, session change, song change and Refresh only.

### Key Entities

- **Task card**: task id, key, kind, role and title, assignment version, region, tracks, provider profile, model, mock flag, state, dispatch intent, moves, last reason, budget view, last result.
- **Budget view**: allowed calls, attempts, reserved micro-units, currency, known/unknown usage attempts, token sums, reported cost.
- **Last result**: candidate record hash, version, branch, note counts, provenance, time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of card fields in the fixtures equal the stored values (oracle computed directly from the records).
- **SC-002**: 100% of unknown-usage attempts, mock results and unrecorded models are labelled as such; zero card texts contain a percentage or estimate.
- **SC-003**: Zero writes: store digest identical before and after reading cards; zero network attempts.
- **SC-004**: Every card is reachable with the keyboard and has an accessible name.

## Assumptions

- The newest stored candidate of a task is its last result (storage order).
- Provider profile display names (MG-483) are not resolved here; the opaque id is shown (no credential is ever involved).
- The panel is not docked (shell integration seam, as MG-444/467).

## Non-goals

- Retrying, reassigning, approving or cancelling from a card (MG-457..461).
- Showing prompts, transcripts or private model reasoning.
