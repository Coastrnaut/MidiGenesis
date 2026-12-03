# Feature Specification: MG-633 Provider batch campaigns

**Feature Branch**: `feat/mg-633-batch-campaigns` (spec directory `633-mg-633-provider-batch-campaigns`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-633 Provider batch campaigns: Let a campaign run the song stages for N briefs with Qwen for volume and Claude for leverage points inside the budget reservation, with checkpoint and resume (research EP-12). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: A mocked 4-brief run resumes after interruption with no duplicate spend; reservations are visible; uncertain requests are never resent automatically. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead's production strategy (docs/lab/production-strategy.md, section 3 "One full song (stages S0-S8)" and
section 7 corrections) makes a song in stages: Claude at the leverage points (song spec, plan with hook, final
critique), local Qwen for the volume work (alternative hooks, first-pass critique, pairwise selection) and offline
engines, compiler and metrics for everything else. The engineering proposal EP-12 (docs/lab/engineering-plan.md)
asks that a campaign runs those stages for N briefs inside the budget reservation, with checkpoint and resume; today
the `campaign` command is offline only and nothing can run the stages for several briefs with providers. A 4-track EP
is the research lead's first album-scale target, so a 4-brief campaign is the acceptance size.

Predecessor divergence: the plan names MG-632 (owner preference loop) as the conservative predecessor. MG-632 is being
built at the same time on disjoint files and is not recorded yet; this feature neither reads nor changes its files.
The preference loop may later feed the selection stage; nothing here depends on it.

## Clarifications

### Session 2026-12-03

Autonomous run (lead rule): documented reversible defaults, not owner approvals. Owner blocker outside this feature:
a real Claude/Qwen campaign needs a new owner-approved spend cap (none is assumed; mocks only here).

- Q: Where are campaign records kept durably, and is a new store table needed? → A: No new table. The campaign, its step requests, results, decisions, releases and the person's resolutions are events in the song workspace event log (the MG-593/MG-631 write-ahead event pattern, subject = workspace id, `campaign.*` kinds); stage outputs are content-addressed blobs; money is held only in the existing MG-485 budget ledger under one session budget per campaign, with one role budget per provider lane.
- Q: What happens on resume to a reservation that was never marked dispatched? → A: The ledger proves it was never sent (the provider is called only after the dispatch mark commits), so the campaign releases it with no charge (settled failed_unsent), records a release event and sends that stage again once. If generic startup recovery already marked it uncertain before the campaign resumed, the campaign holds it for the person like any uncertain request (no automatic action), and the explanation says it was never sent.
- Q: What counts as uncertain? → A: A step request with no stored result whose reservation is dispatched, uncertain, or settled (completed or failed) by the provider layer: in each case a request may have reached the provider. Such steps are never resent automatically; their brief is held while the other briefs continue.
- Q: When does a retry need the duplicate-charge acknowledgement? → A: When the reservation was dispatched and the lane is billable (a reserved cost above zero or unknown). A never-dispatched held request can be retried without it. Abandon never needs it. Only a person (not an agent or the system) may resolve.
- Q: How is the interruption demonstrated without killing a process? → A: The run takes an optional stop hook called at three named points (after the reservation and request record, before the send; after the send, before the result is stored; after the result is stored, before the decision); returning true stops the run exactly there, as a crash would. For "after send", a budget port that refuses to settle leaves the reservation dispatched (the state a crash during the send leaves); a second variant lets the provider layer settle first (completed without result). A new campaign object over the same store then resumes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the song stages for several briefs within a budget (Priority: P1)

The person gives a campaign a list of briefs (for example the four songs of an EP), a budget for the campaign and the
two providers they connected (Claude and a local Qwen). The campaign takes each brief through the song stages in
order: stages marked for Claude go to Claude, volume stages go to Qwen and offline stages run locally. Every provider
request is reserved against the campaign budget before it can be sent; when the budget would be exceeded the campaign
stops before sending and says so.

**Why this priority**: This is the feature: a batch of songs without the person driving every stage.

**Independent Test**: A 4-brief campaign with mock Claude and mock Qwen providers (labelled mock) completes every
stage of every brief; each provider stage was sent exactly once to the provider of its lane; the budget shows one
charged reservation per provider request.

**Acceptance Scenarios**:

1. **Given** 4 briefs, the default stage table and mock providers, **When** the campaign runs, **Then** every brief
   reaches the last stage, Claude-lane stages reached only the Claude provider and Qwen-lane stages only the Qwen
   provider, and offline stages contacted no provider.
2. **Given** a budget that admits fewer requests than the campaign needs, **When** it runs, **Then** it stops before
   the first request the budget refuses, nothing is sent for that request, and the stop reason names the budget.
3. **Given** a stage reply that fails its guard, **When** the stage allows a repair turn, **Then** exactly one repair
   request is made (reserved like any other); a second failure stops that brief only, the other briefs continue.

---

### User Story 2 - Resume after an interruption without paying twice (Priority: P1)

The application or machine stops in the middle of a campaign. When the person resumes it, finished stages are not
repeated, a stored result that was not yet acted on is used without asking any provider again, and a request whose
outcome is unknown (it may have been sent and charged) is held for the person: it is never resent automatically.

**Why this priority**: Without safe resume a batch run either loses work or risks paying twice; the acceptance asks
for no duplicate spend.

**Independent Test**: The 4-brief mocked run is interrupted at each of three points (after reservation but before the
send, after the send but before the result is stored, after the result is stored but before the campaign moved on),
then resumed; across the interrupted and resumed runs every provider stage was sent at most once, except a retry the
person explicitly chose; the budget totals before and after resume show no second charge.

**Acceptance Scenarios**:

1. **Given** an interruption after the reservation but before the send, **When** the campaign resumes, **Then** the
   never-sent reservation is released without charge and the stage is sent once.
2. **Given** an interruption after the send but before the result was stored, **When** the campaign resumes, **Then**
   that stage is shown as uncertain with a plain explanation that a charge may already have occurred, its brief is
   held, the other briefs continue, and no request is resent.
3. **Given** an interruption after the result was stored but before the campaign moved on, **When** it resumes,
   **Then** the stored result is used, the campaign moves on and the provider is not asked again.
4. **Given** an uncertain stage, **When** the person chooses retry, **Then** retry is refused unless the person
   acknowledged a possible duplicate charge; with the acknowledgement exactly one new request is made. **When** the
   person chooses abandon, **Then** the brief stops and nothing is sent.

---

### User Story 3 - See the reservations and the campaign state (Priority: P2)

At any time, without contacting a provider, the person can see the campaign: each brief and stage with its state, and
for each provider request its reservation (lane, model label, reserved and charged amounts, state), the totals per
lane against their limits, and every decision waiting for the person.

**Why this priority**: The acceptance asks that reservations are visible; the person must be able to judge spend
before resuming.

**Independent Test**: After a partial run the view lists every reservation with its state; the view's totals equal
the budget ledger's totals; reading the view writes nothing.

**Acceptance Scenarios**:

1. **Given** a run interrupted mid-campaign, **When** the person opens the view, **Then** every reservation appears
   with lane, state (reserved, dispatched, completed, uncertain, released) and amounts, and the view states whether
   the providers were mocks.
2. **Given** the view, **When** it is read twice with no action in between, **Then** both reads are identical and
   nothing was written.

### Edge Cases

- A brief list that is empty, longer than the maximum, or with an empty or oversized brief: refused before anything is
  recorded.
- A provider lane that a stage needs is not connected: refused before anything is recorded; no silent fallback to the
  other provider or to offline.
- A lane's provider whose budget binding names another budget or role than the campaign's: refused before sending.
- The workspace is read-only, or a write fails after a reservation: the reservation is released and the campaign stops
  (persistence failure pauses billable work).
- The provider returns a failure (rate limit, refusal, truncation): stored as the stage's result, the brief is held, the
  request is never resent automatically.
- An interruption leaves a reservation that the generic startup recovery already marked uncertain: the campaign holds
  it for the person like any other uncertain request.
- Resume is called twice in a row: the second call changes nothing.
- A campaign id that does not exist, or a resolution for a stage that is not waiting: refused with a named error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A campaign MUST be created from 1..64 briefs, a stage table (default: the research song stages S0-S8
  with section 7 corrections), a budget limit and a lane binding, and MUST be recorded durably before any request.
- **FR-002**: Every stage MUST belong to exactly one lane: Claude (leverage), Qwen (volume) or offline. Provider stages
  MUST reach only the provider supplied for their lane through the caller's provider chain; offline stages MUST contact
  no provider.
- **FR-003**: Before any provider request the campaign MUST reserve its worst-case usage in the durable budget ledger
  under the campaign's budget, and MUST record a write-ahead request record naming that reservation, before the
  request can be sent. A refused reservation MUST stop the campaign with nothing sent.
- **FR-004**: The provider MUST be called only after the reservation is marked dispatched, and at most once per
  reservation.
- **FR-005**: A validated stage result MUST be stored durably before the campaign acts on it; the decision that moves
  the brief on MUST be stored separately, so resume can finish an undecided result without asking any provider.
- **FR-006**: Resume MUST: skip decided stages; finish stored-but-undecided results without a provider call; release a
  reservation that was never dispatched (no charge) and send that stage again; hold every stage whose request may have
  been sent but has no stored result (dispatched, uncertain, or completed without result) as uncertain, never resending
  it. These rules match the MG-341 journal (never_sent vs unknown, no automatic resend of a possibly-sent request) and
  the MG-593 planner (request recorded before send, uncertain listed, never resent); the intended differences (a
  never-dispatched request is not shown as uncertain, and resume sends it once instead of asking) are stated in
  research R4. Opening the workspace or reading the view never resumes a campaign.
- **FR-007**: An uncertain stage MUST be resolved only by the person: retry (requires acknowledging a possible duplicate
  charge when the reservation was dispatched and the lane is billable) or abandon (the brief stops). Resolutions MUST
  be stored before anything else happens.
- **FR-015**: Campaign records MUST live in the existing workspace event log and blob store, and money only in the
  existing budget ledger (one session budget per campaign, one role budget per provider lane); no parallel store.
- **FR-016**: The campaign MUST NOT change the song's revisions, branches or locks: stage outputs are stored records
  only; turning a stage output into a song change stays with the existing reviewed paths (candidates, approval). The
  song's head revision and lock set are identical before and after a campaign run.
- **FR-017**: The campaign MUST make no network connection of its own; the only outbound path is the caller's
  provider instance for a lane. With mocks, nothing leaves the process.
- **FR-018**: Keyboard access: this feature adds no user interface (non-goal); any later campaign panel inherits the
  studio's keyboard and accessibility rules. The view is plain data (JSON) usable by such a panel or a CLI.
- **FR-008**: A provider failure MUST be stored as the stage's result and hold its brief; it MUST NOT be retried or sent
  to another provider automatically.
- **FR-009**: A stage reply that fails its guard MAY get at most one repair turn (per stage setting), reserved like any
  request; a second failure stops that brief only.
- **FR-010**: A read-only campaign view MUST list briefs, stages, states, every reservation (lane, model label,
  reserved and charged amounts, state), per-lane totals and limits, pending person decisions, and whether any provider
  was a mock; reading it MUST write nothing and contact no provider.
- **FR-011**: Stored records MUST hold labels, hashes, opaque ids and validated stage outputs only: no credentials,
  endpoint addresses, raw provider replies or personal paths.
- **FR-012**: Mock providers MUST be labelled mock in the stored records and the view, and never counted as real models.
- **FR-013**: The campaign logic MUST be part of the Qt-free, network-free core; providers reach it only as provider
  instances built by the caller (the studio's provider chain with its consent, privacy, audit and budget layers).
- **FR-014**: Existing behaviour (offline `campaign` command, MG-593 planner, MG-631 judge, budget ledger, request
  journal) MUST stay unchanged.

### Non-goals

- No real provider run and no spend (mocks only; a real campaign needs a new owner-approved cap).
- No new GUI panel or CLI command in this feature (the view is a core read model; presentation is a follow-up).
- No new stage prompts: stage requests and guards come from a caller-supplied stage handler; wiring the prompt kit
  stages and the composer to the handler is a follow-up.
- No parallel execution of briefs (sequential, deterministic order).
- No automatic budget renewal.

### Key Entities

- **Campaign**: id, label, briefs (id and stored text), stage table, budget label and limits, lane bindings, mock flag.
- **Stage**: key, title, lane, output token limit, repair turns (0 or 1).
- **Step request**: campaign, brief, stage, turn, reservation id, request digest, lane, provider label, mock flag.
- **Step result**: status (accepted, refused, provider failed, offline done), stored output (hash), reasons, usage.
- **Step decision**: advance, repair, brief failed, brief held.
- **Resolution**: the person's retry (with acknowledgement) or abandon of an uncertain step.
- **Campaign view**: the folded state plus the reservation list and totals from the budget ledger.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A mocked 4-brief campaign completes all stages of all briefs with exactly one provider request per
  provider stage and one charged reservation per request.
- **SC-002**: Interrupted at each of the three points and resumed, the total provider requests and the total charged
  amount equal those of an uninterrupted run, except for requests the person explicitly retried.
- **SC-003**: 100% of uncertain requests are held for the person; 0 are resent without the person's choice.
- **SC-004**: The view lists 100% of the campaign's reservations, and its totals equal the budget ledger's totals.
- **SC-005**: A 4-brief mocked campaign with the default stage table runs in under 10 seconds on the build host.

## Assumptions

- The default stage table follows production-strategy.md section 3 with the section 7 corrections (S1 and S2 merged
  into "plan with hook", an S1.5 offline lint); the table is data and can be changed per campaign.
- Local Qwen requests are reserved too (request and token counts; cost zero unless the person priced the model).
- The caller builds the lane providers with the persistent budget layer bound to the campaign's budget label, so the
  layer adopts the campaign's reservation instead of reserving again (the existing MG-494 adoption seam).
- Interruptions are emulated in tests by stopping the run at the named points and by a budget port that fails to
  settle (the state a crash leaves), not by killing a process.
