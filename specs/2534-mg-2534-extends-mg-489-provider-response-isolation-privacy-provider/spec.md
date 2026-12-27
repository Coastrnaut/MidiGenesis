# Feature Specification: A rejected model answer provably leaves the song untouched (MG-2534)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2534-mg-2534-extends-mg-489-provider-response-isolation-privacy-provider`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2534 (R8-261; unit R-IDEA-41647), a rule-8 addition to the passed MG-489 provider response isolation,
started under owner decisions 311 and 323. AC-1: the unexpected-tool assertion is one layer and the redirect refusal
sits in one shared transport; show every provider route is covered. AC-2: after a denied proposal the head, note
identities and lock map are byte-identical. AC-3: a critique-only role's edit attempt is refused by role policy end to
end and the workspace hash stays unchanged. AC-4: a local structured-output reply with a mismatching note payload gets a
typed refusal, the notes are unchanged and nothing is truncated. AC-5: a correction offer after a typed invalid result.
AC-6: plan schema and meaning checks with limited repair (MG-173) tested together with isolation.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which built-in roles count as critique-only? → A: Every built-in MG-218 profile that its contract marks as not proposing changes
  (analysts, the independent critic, the reviewer, the coordinator); planning and generation roles keep proposing.
- Q: What does "ask again" create, given that a quarantined result has no stored candidate? → A: A new role request on
  the same task and base version with the fixed issue lines appended; it goes through the ordinary consent, budget and
  outbound-content display and is recorded before it is sent. It is never the MG-456 candidate correction.
- Q: What happens to a correction offer when the song has moved on? → A: "Ask again" is refused with
  `ws.service.stale` when the head is no longer the result's base version; "edit by hand" and "discard" stay available.
- Q: Where does the route table live, and how is a missing route detected? → A: In the Qt-free core as a fixed list
  keyed by the route kinds the factory and the studio can build; a check enumerates every route kind and fails when one
  has no row (so a new route cannot be added without its row).
- Q: Is the song fingerprint stored anywhere? → A: No; it is computed on demand from the workspace (head, branches,
  notes with identities and values, locks) as canonical bytes for comparison and is never persisted.

### Session 2026-12-23

Independent reader's repair (reader acc0, 2026-12-23), recorded as the answer of this autonomous run.

- Q: Must the two answer-less routes (claude_models, local_detect) show both unoffered-tool layers? → A: No; every route
  that carries model answers shows both layers; claude_models and local_detect carry none and are checked for the
  redirect refusal only (SC-003, as data-model.md already says).

## Background

MG-489 made every model answer pass one deterministic isolation check: injection phrases, malformed JSON, oversized
content, hidden characters and tools that were not offered are denied before musical code sees them. The full review of
2026-12-12 found that its tests prove the check itself, not what surrounds it: the unoffered-tool refusal is shown at one
layer only, the redirect refusal is tested on one transport, and no test shows that a rejected answer leaves the song,
its note identities and its locks exactly as they were. A role that should only critique is kept from editing only
because it is not offered the edit tool; nothing refuses the role itself. A local model's structured answer that does
not match the schema is refused, but no test shows the notes were not partly applied. After a typed invalid result the
musician is not offered a way to correct it, and the bounded repair of plan answers (MG-173) is not tested together with
isolation.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A rejected answer changes nothing in the song (Priority: P1)

A role answers with a proposal that is denied, by isolation or by the ingestion checks (wrong schema, outside the task
scope, touching a locked note). The musician's song is exactly as before: the same head version, the same notes with
the same identities and values, the same locks.

**Why this priority**: AC-2 and AC-4; a refusal that leaves half a change behind silently corrupts the song.

**Independent Test**: a planted workspace; each kind of invalid answer is fed through the ingestion and storage path;
before and after, the head, the note identity list and the lock map are compared byte for byte.

**Acceptance Scenarios**:

1. **Given** a planted song with locks, **When** an answer denied by isolation (injection, unexpected tool, malformed
   JSON, oversized) is ingested, **Then** it is quarantined with its typed code and the head, note identities and lock
   map are byte-identical.
2. **Given** a valid-JSON answer whose patch touches a locked note or a bar outside the task scope, **When** it is
   ingested, **Then** it is quarantined and nothing is stored; the three comparisons are byte-identical.
3. **Given** a local model (LM Studio route, scripted mock) whose structured answer carries 40 note additions of which
   the 31st violates the schema, **When** it is ingested, **Then** the refusal is typed, none of the 40 notes is
   applied (no partial apply of the first 30), and the song's note count and values are unchanged.
4. **Given** a structured answer cut off by the token limit, **When** it is ingested, **Then** it is refused as
   truncated (`structured.truncated` on the structured route, `ingest.provider` naming the stop reason in role result
   ingestion) and never repaired or applied in part.

---

### User Story 2 - A critique-only role cannot edit, whatever it tries (Priority: P1)

Roles such as the independent critic only critique. If such a role returns a note patch, or calls the propose tool
(for example because a misconfigured tool set offered it), the role policy refuses the pair of that actor and that
action. This holds even when the generic unoffered-tool filter would not catch it.

**Why this priority**: AC-3; least privilege must not depend on one filter.

**Independent Test**: a planted session where the critic is offered the propose tool by a deliberately wrong tool set,
and a second run where the critic's final result carries a patch; both are refused with the role-policy code and the
workspace hash is unchanged.

**Acceptance Scenarios**:

1. **Given** a critique-only role whose final result carries a non-empty note patch, **When** it is ingested, **Then**
   it is quarantined with `ingest.role_action` and nothing is stored.
2. **Given** a critique-only role that calls the propose tool, **When** the tool runs, **Then** it answers with the
   error `orch.songtool.not_permitted`, nothing is staged, and the workspace hash is unchanged.
3. **Given** a critique-only role whose result carries only a summary and findings, **When** it is ingested, **Then** it
   is accepted as a summary (unchanged behaviour).
4. **Given** a role id that is not a built-in role profile, **When** it proposes, **Then** the old route applies (the
   MG-489 and MG-362 checks only).

---

### User Story 3 - Every route has two unoffered-tool layers and refuses redirects (Priority: P2)

Whichever route the studio uses (Claude Messages, Claude batch, the Claude model listing and connect check, a compatible
or LM Studio local server, local detection, the Claude Code CLI route, or the MCP role tools), an answer that calls a
tool that was not offered is refused twice independently: once by isolation and once where tools are dispatched or
ingested. Every HTTP route refuses a redirect and names where it pointed; nothing follows it.

**Why this priority**: AC-1; a route added later must not slip past either layer.

**Independent Test**: a route table names every provider route with its transport and its two layers; a check fails
when a route is missing from the table; for each route a planted answer with an unoffered tool is refused by layer two
even when layer one is bypassed in the test, and each HTTP route answered with a planted 302 on loopback is refused
with `net.redirect`.

**Acceptance Scenarios**:

1. **Given** each route in the table, **When** a planted answer calls an unoffered tool, **Then** the isolation layer
   refuses it with `response.unexpected_tool`, and when the same answer reaches the dispatch or ingestion step directly,
   that step refuses it with `tool.unknown` or `ingest.tool_call`; no tool runs.
2. **Given** each HTTP route, **When** the planted loopback server answers 302 to another host, **Then** the call fails
   with `net.redirect`, names the target host and its policy decision, and no second request is made.
3. **Given** the Claude Code CLI route and the MCP role tools, **When** the table is checked, **Then** they are listed
   as having no HTTP redirect surface in MidiGenesis, with both tool layers still asserted.

---

### User Story 4 - After a typed invalid result, the musician can correct it (Priority: P2)

When a role's result is refused, the musician gets a correction offer: the typed code, the fixed issue lines (never the
model's text) and the actions they may take: ask again with the issue lines (a new request, shown and consented to like
any other call), edit by hand, or discard. Nothing is resent automatically.

**Why this priority**: AC-5; a refusal without a way forward is a dead end.

**Independent Test**: planted quarantined results of each kind give a correction offer with the right code, lines and
actions; building the offer contacts no provider and writes nothing.

**Acceptance Scenarios**:

1. **Given** a quarantined result, **When** the offer is built, **Then** it names the code, up to the standard issue
   line limit of fixed lines, and the actions ask again, edit by hand and discard.
2. **Given** an isolation denial for injection, **When** the offer is built, **Then** "ask again" is offered without
   the model's text in the new request and the issue lines never quote the model.
3. **Given** the offer, **When** an agent or the system (not the person) chooses "ask again", **Then** it is refused
   with `orch.correction.not_permitted`; no request is sent.

---

### User Story 5 - Plan repair stays bounded and never repairs a denial (Priority: P3)

When a plan answer is well formed but fails the plan schema or a meaning check, the bounded repair of MG-173 asks again
up to its limit. When an answer is denied by isolation, it is never repaired.

**Why this priority**: AC-6; the two layers must work together without unbounded or unsafe retries.

**Independent Test**: a factory chain over a scripted mock: a schema-failing plan then a valid plan is accepted after
one repair; three failing plans with a limit of 2 attempts end in a typed failure after exactly 2 sends; an injection
answer ends after exactly 1 send.

**Acceptance Scenarios**:

1. **Given** a limit of 2 attempts, **When** the first plan fails a meaning check and the second is valid, **Then** the
   plan is accepted and exactly 2 sends were made.
2. **Given** a limit of 2 attempts, **When** both plans fail, **Then** the result is a typed failure after exactly 2
   sends and no third send.
3. **Given** an answer denied by isolation, **When** it returns through the chain, **Then** exactly 1 send was made and
   the failure keeps the provider's reported usage.

### Edge Cases

- A denial whose usage was reported still counts toward the budget (MG-489 behaviour, unchanged).
- A quarantined result never creates a candidate draft branch; the comparison includes the branch list.
- A critique-only role that calls a read or analyze tool keeps working; only propose actions are refused.
- A built-in role whose profile proposes changes behaves as before.
- Mock answers are labelled mock in every record and never count as a real model's results.
- A choice on an offer that was already decided (asked again, edited or discarded) is refused with
  `orch.correction.decided`; an offer for a result that is not quarantined is refused with `orch.correction.accepted`;
  "ask again" after the head
  moved is refused with `ws.service.stale`.
- A redirect with no Location header still fails as `net.redirect` without naming a target.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST keep a table of every provider route naming its transport (shared guarded HTTP, Claude
  Code CLI process, MCP stdio) and its two unoffered-tool layers; a check MUST fail when a route constructed in the
  product is missing from the table.
- **FR-002**: For every route, an answer calling an unoffered tool MUST be refused by isolation and, independently, by
  the dispatch or ingestion step; no tool may run in either case.
- **FR-003**: Every HTTP route MUST go through the shared guarded transport and refuse a 3xx answer with `net.redirect`,
  naming only the target host and its policy decision; a redirect MUST never be followed and nothing is resent.
- **FR-004**: After any quarantined role result or tool run, the workspace head, the branch list, every note's identity
  and values, and the lock map MUST be byte-identical to before.
- **FR-005**: A structured answer is applied whole or not at all: a schema mismatch anywhere in its note payload MUST
  refuse the whole answer with a typed code, and a truncated answer MUST be refused, never repaired or applied in part.
- **FR-006**: A role whose built-in profile does not propose changes MUST be refused when its final result carries a
  non-empty note patch (`ingest.role_action`) and when it calls the propose tool (`orch.songtool.not_permitted`),
  independent of which tools it was offered.
- **FR-007**: A role id that is not a built-in profile MUST take the old route (MG-362 and MG-489 checks only).
- **FR-008**: For a quarantined result the product MUST build a correction offer holding the typed code, fixed issue
  lines (never model text) and the actions ask again, edit by hand and discard; building it MUST write nothing and send
  nothing.
- **FR-009**: Only the person may choose "ask again"; that choice MUST start a new request through the ordinary consent,
  budget and outbound-content display, never an automatic resend, provider switch or fallback. The new request is a
  role request on the same task and base version with the fixed issue lines appended, recorded before it is sent.
- **FR-010**: Plan answers that fail the schema or a meaning check MUST be repaired at most up to the configured attempt
  limit (MG-173); answers denied by isolation MUST NOT be repaired and MUST keep the reported usage.
- **FR-011**: Tests make zero outbound connections: scripted mocks, replays and planted loopback servers only; no
  credential is read or logged; no new stored field holds prompts, responses or credentials.

### Key Entities

- **Route table**: fixed Qt-free list keyed by route kind; route id, transport kind, isolation layer present, dispatch/ingestion layer, redirect surface.
- **Song fingerprint**: head revision, branch list, note identities with values, lock map; computed on demand as
  canonical bytes, never stored.
- **Role action policy**: built-in role id, whether it may propose; unknown ids take the old route.
- **Correction offer**: typed code, fixed issue lines, the allowed actions, the result it belongs to.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted invalid answers (isolation denials, schema, scope, lock and truncation cases) leave the
  song fingerprint byte-identical.
- **SC-002**: 100% of critique-only edit attempts (patch in result, propose call) are refused by role policy and leave
  the workspace hash unchanged; 100% of their summary-only results are still accepted.
- **SC-003**: Every route that carries model answers shows both unoffered-tool layers; claude_models and local_detect
  carry none and are checked for the redirect refusal only. Every HTTP route refuses a planted redirect with no second
  request.
- **SC-004**: Every quarantined result kind yields a correction offer with 0 model-text quotes and 0 sends.
- **SC-005**: Repair sends never exceed the attempt limit, and isolation denials always end after exactly 1 send.
- **SC-006**: All existing MG-489 and MG-362 tests pass unchanged.

## Traceability

- AC-1 → User Story 3, FR-001..FR-003, SC-003. AC-2 → User Story 1, FR-004, SC-001. AC-3 → User Story 2, FR-006,
  FR-007, SC-002. AC-4 → User Story 1 scenarios 3-4, FR-005, SC-001. AC-5 → User Story 4, FR-008, FR-009, SC-004.
  AC-6 → User Story 5, FR-010, SC-005. Old route → FR-007, SC-006.

## Assumptions

- "Lock map" means the track, chord, section, note and region locks of the song as stored in the workspace.
- The CLI route and the MCP role tools have no HTTP redirect surface inside MidiGenesis; redirects inside the Claude Code
  CLI process are outside the product's transport and are recorded as such.
- The studio window display of the correction offer is a GUI split for the studio window slot (proposed new id); this
  feature delivers the core offer data and its tests.
- Built-in role profiles are the 20 documented MG-218 contracts.
