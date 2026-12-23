# Feature Specification: MG-2528 Role routing privacy and next steps (extends MG-484)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `2528-mg-2528-extends-mg-484-role-routing-privacy-provider-consent-or-spen`)

**Created**: 2026-12-22

**Status**: Implemented on `feat/r7-g012-privacy`; corrected against the code of 2026-12-22 before it was built

**Input**: User description: "MG-2528 Extends MG-484 Role routing (privacy, provider, consent or spend), rule-8 addition
(R8-255; CX007-0204, P-E-0167, RR19-0013, R-B-0015). AC-1 show the fields and tools a remote job will send in the consent
dialog before the job (backlog.r8_255.ac01). AC-2 suggest a remote model only after a local failure, in the provider call
log (backlog.r8_255.ac02). AC-3 send low reasoning effort in the local plan request body (backlog.r8_255.ac03). AC-4 prompt
retained and a next-step hint after an unavailable (not missing) dispatch (backlog.r8_255.ac04). Each test fails when MG-484
behaviour is reverted to its passed state."

**Extends**: MG-484 (pass): per-role and per-task routing to Claude, local Qwen or offline, recorded profile and model, an
unavailable choice fails safely with no fallback. This feature adds four residual asks on top; MG-484's selection order,
refusal codes and records are unchanged.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which request parts count as "fields" in the outbound summary? → A: The fixed list system, turns (count), tools
  (names), earlier tool calls (count), tool results (count), output limit, reasoning, response format, grammar.
- Q: The studio's consent is given per destination and model and covers later jobs too, so which job does the dialog
  describe? → A: Both. It always lists every part a request under this grant can hold and every tool a role can be
  offered; when the job is known at that moment (planning a song with Claude) it first describes that job. A dialog that
  described only the first job would be untrue for the next one.
- Q: What is "local"? → A: A model server on this computer (a loopback address). An OpenAI-compatible server elsewhere is
  remote: its jobs are summarised and its failure suggests nothing.
- Q: Is the outbound summary shown again for every remote job of the same role? → A: Shown with every consent prompt; a
  standing grant still records the summary in the call log for each job, so the person can see it afterwards.
- Q: What does "local failure" include for the remote suggestion? → A: Any failed local dispatch of the role: unavailable,
  provider missing, provider failure or a refused output; not a cancelled one and not a consent the person declined.
- Q: How is the kept prompt returned? → A: The dispatch result carries the unchanged request and its digest; the caller
  keeps it in its own draft. Nothing is written to the routing table.
- Q: Which reason classes get which next-step hint? → A: "not running" -> start the local server; "not configured" ->
  configure the profile; "consent declined" -> grant consent or choose another route; anything else -> choose another
  route. The text never names a key or a path.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Before a remote job, I see exactly what kinds of data and which tools it will send (Priority: P1)

The musician routed the arranger role to Claude. Before the first remote job of that role is sent, the consent dialog
lists the request fields that will leave the computer (for example: system instructions, the song plan, the bar range,
earlier turns) and the names of the musical tools the model may call. It lists names and counts only, never the content.
If the person declines, nothing is sent.

**Why this priority**: Consent is only informed when the person sees what is sent.

**Independent Test**: Build the outbound summary for a routed remote request with a mock provider: the summary lists the
field names present in the request and the tool names, contains none of the planted prompt text, and the mock records
zero sends while consent is not given.

**Acceptance Scenarios**:

1. **Given** a role routed to a remote profile and a request with system text, two turns and three tools, **When** the
   outbound summary is built, **Then** it names those fields and the three tool names and no content.
2. **Given** consent is declined, **When** the job would be dispatched, **Then** zero requests reach the mock and the call
   log records "declined before send".
3. **Given** a route to this computer or offline, **When** the job is dispatched, **Then** its record has no outbound
   summary, because nothing leaves the computer.
4. **Given** the studio's consent dialog for the configured provider, **When** it opens, **Then** it lists the parts and
   every tool name a request can hold.

---

### User Story 2 - A remote model is suggested only after the local one has failed (Priority: P1)

The musician runs the bass role on local Qwen. MidiGenesis never suggests a remote model before trying the local one. If
the local dispatch fails (unavailable, refused or failed), the provider call log adds a suggestion line "a remote profile
is available for this role" with the profile name, and nothing is switched or sent: the person decides.

**Why this priority**: Suggesting remote first nudges data off the machine; switching silently is forbidden.

**Independent Test**: With a mock local provider that succeeds, the call log has no remote suggestion; with one that
fails, the log has exactly one suggestion after the failure entry, and the remote mock records zero sends.

**Acceptance Scenarios**:

1. **Given** a successful local dispatch, **When** the call log is read, **Then** it contains no remote suggestion.
2. **Given** a failed local dispatch and a configured remote profile, **When** the call log is read, **Then** exactly one
   suggestion follows the failure entry and the remote provider received nothing.
3. **Given** a failed local dispatch and no remote profile, **When** the call log is read, **Then** no suggestion appears.

---

### User Story 3 - Local plans are asked for with low reasoning effort (Priority: P2)

When the plan stage is routed to the local model, the request body asks for low reasoning effort, so most of the local
output budget goes to the plan rather than to hidden reasoning.

**Why this priority**: Measured in research (local output mostly reasoning); it saves time but is not a privacy rule.

**Independent Test**: Capture the request a routed local plan dispatch hands to a mock local provider: its reasoning
setting is "low"; a request that names its own setting keeps it.

**Acceptance Scenarios**:

1. **Given** a plan request with no reasoning setting routed to a local profile, **When** it is dispatched, **Then** the
   mock receives reasoning "low".
2. **Given** a plan request that names "medium", **When** it is dispatched, **Then** the mock receives "medium".
3. **Given** the same plan routed through the role dispatcher to a local profile, **When** the local request body is
   built, **Then** it carries the low reasoning-effort field (the dispatcher neither drops nor overwrites the setting).

---

### User Story 4 - When my chosen model is unavailable, my prompt is kept and I am told what to do next (Priority: P1)

The person's chosen profile exists but is unavailable (for example LM Studio is not running, or consent was declined).
The dispatch fails as in MG-484, but the request the person wrote is kept for a retry, and the message names one next step
that fits the reason (start the local server, grant consent, or pick another route). A profile that does not exist at all
keeps its own MG-484 message.

**Why this priority**: Losing the prompt on an unavailable route wastes the person's work.

**Independent Test**: Dispatch to an unavailable profile: the result carries the unchanged request (same digest), the
failure code stays `routing.profile_unavailable`, and the hint text matches the reason; for a missing profile the code is
`routing.profile_missing` and the hint differs.

**Acceptance Scenarios**:

1. **Given** an unavailable local profile (reason "not running"), **When** dispatched, **Then** the request is returned
   unchanged with the hint to start the local server, and zero sends happen.
2. **Given** an unavailable remote profile (reason "consent declined"), **When** dispatched, **Then** the hint names
   granting consent or choosing another route; nothing switches.
3. **Given** a missing profile, **When** dispatched, **Then** the MG-484 code and message stay as before and no
   unavailable hint is shown.

### Edge Cases

- A request with no tools: the summary says "no tools".
- A request whose tool list exceeds the per-role cap of 20: the summary lists the 20 sent tools only (MG-484/role cap).
- Several local failures in one session: at most one suggestion per role per session.
- A stored routing table from before this feature: reads unchanged; no field is added to it.
- An availability reason that is not one of the known ones: a generic next step ("choose another route").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before every remote send of a routed job, the system MUST produce an outbound summary listing the
  request field names present and the tool names offered, with counts, and no content.
- **FR-002**: The consent dialog MUST name the parts and the tools a request can hold, and the parts of the job at hand
  when that job is known; declining MUST result in zero sends and a "declined before send"
  call-log entry: the `routing.profile_unavailable` record whose next step has the class `consent_declined`.
- **FR-014**: Because the dialog text is longer than before, a stored "always allow" for the earlier text MUST NOT count for it: the
  person is asked once more. The text number of each changed text is above every number used before (test_consent_dialog,
  `providerTextsKeepTheirNumbers`, `anEarlierYesIsAskedAgainAndCountsForOneKindOnly`).
- **FR-003**: The summary MUST contain no prompt text, response text, key, credential or file path.
- **FR-004**: A remote-profile suggestion MUST appear in the provider call log only after a failed (not cancelled, not refused by the person) local dispatch of
  the same role, at most once per role per session, and only when a remote profile is configured.
- **FR-012**: For a standing grant, every remote job MUST still record its outbound summary in the call log.
- **FR-005**: A suggestion MUST NOT switch the route, send anything or grant consent.
- **FR-013**: The studio's own song plan on a model server on this computer MUST ask for reasoning "low" in the body it
  sends (it sent no setting before); other uses of that server are unchanged.
- **FR-006**: A plan request routed to a local profile with no reasoning setting MUST be sent with reasoning "low" and
  the local request body MUST carry the low reasoning-effort field; an explicit valid setting MUST be kept; the role
  dispatcher MUST NOT drop or overwrite it. What remote routes receive is unchanged by this feature.
- **FR-007**: A dispatch to an existing but unavailable profile MUST return the unchanged request (same request digest)
  for retry, keep the failure code `routing.profile_unavailable`, and add one next-step hint chosen from the reason.
- **FR-008**: A missing profile MUST keep MG-484's `routing.profile_missing` code and message without the unavailable hint.
- **FR-009**: Stored routing tables and dispatch records written before this feature MUST read unchanged; new record
  fields MUST be optional and absent fields take the old route.
- **FR-010**: Tests MUST use mock providers only (no provider call, no spend); mocks MUST NOT count as real models.
- **FR-011**: Each acceptance test (`backlog.r8_255.ac01`..`ac04`) MUST fail when the MG-484 behaviour is restored without
  this feature (planted reversion).

### Key Entities

- **Outbound summary**: part names with counts and tool names. The record beside it names the profile and its server.
- **Call-log entry**: role, task, kind (dispatched, failed, declined before send, remote suggested), profile id.
- **Next-step hint**: reason class (not running, not configured, consent declined, other) and one fixed sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of declined consent cases, zero requests reach a provider.
- **SC-002**: Summaries in all tests contain zero bytes of the planted prompt text.
- **SC-003**: The number of remote suggestions before any local failure is 0 in all tests.
- **SC-004**: Every local plan request without a setting asks for low effort in all tests.
- **SC-005**: After an unavailable dispatch the returned request digest equals the original in 100% of cases.

## Assumptions

- The consent dialog shows the consent request's own text, so no widget change and no studio-window split is needed.
- The role dispatcher (`RoutedDispatcher`, MG-484) has no caller in the product today: only tests use it. The call-log
  summary, the suggestion, the kept request and the next step therefore reach a person only when a product route adopts
  the dispatcher. The dialog text (US1) and the low reasoning of the studio's local plan (FR-013) are in use now.
- "Fields" means the request's parts (system text, turns, tools, output limits, reasoning), not MGL fields.
- No metric registry row and no CHART change (decision 325).

## Notes

- Proposed new id: a product route (the studio's role runs) uses the role dispatcher, so that its log, suggestion, kept
  request and next step are shown to a person.
