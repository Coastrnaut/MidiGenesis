# Feature Specification: MG-1331 A key-ring connect never certifies the pin without a matching reply; the local plan call proves its grant, its one call and its destination

**Feature Branch**: `feat/spec-ahead-3` (spec ahead; build branch chosen by the lead)
**Created**: 2026-12-22
**Status**: Draft
**Ledger**: MG-1331 (CAP-0045, operator, R7-G019 privacy/provider). Builds on MG-1329 (key-ring connect held to the pinned
model; spec ahead, not on main). Input: "Ring-only connect on fresh process, two served models; detect mismatch or missing
returned ID without falsely certifying pinned service. || Fresh project issues local plan call to observed stub; without
grant typed refusal/exit 8 and no call, with grant exactly one and recorded destination. Plant loopback bypass."

**Already on main (AC-2)**: `studio critique run --provider local:qwen` on a freshly imported project (MG-1459, test
`cli.studio_critique.local_qwen`, tests/cli/studio/critique/critique_local_ws_check.cpp: no consent exit 8
`studio.consent.required` with zero connections; one POST with a grant; provenance `endpoint` equal to the stand-in's
origin and `calls` 1) and `studio critique s5a` (MG-1196, `cli.studio_critique_s5a_loopback`). Only the loopback-bypass
plant is missing; this feature adds it and names the proof.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Where is the certification recorded? → A: In the existing per-call record: `pin_held` (MG-657) is the certification and `model_reported` (MG-3798) marks a reply with no model. No new status field. Code fact: today a reply with no model gets the pin as its model and `pin_held` true, a false certification this feature fixes.
- Q: What does "unconfirmed" after the connect mean in records? → A: The connect writes no call record; the run is certified only by records with `pin_held` true, so before the first reply nothing is certified. The connect's "Connected" text describes the list check only and stays as it is.
- Q: What are the two stop reasons? → A: `connect.served_model_mismatch` for another model (MG-1329) and a new `connect.served_model_not_reported` for none; MG-1329 used one code for both, so this feature splits it.
- Q: Which words does a person read? → A: The three words of MG-3995, so that the two records agree: "held" (the answer named exactly the pin), "not held" (another model was asked for or answered) and "not reported" (the answer named no model, or there was no answer). `studio audit export` shows the word of every pinned call as `pin_status` beside `pin_held` (lead, 2026-12-22).
- Q: What about records already written? → A: They are read and stored back as they are. One that says the pin was held although its answer named no model reads "not proven". A record from before MG-3798 cannot say that its answer named no model, so it reads as the older build wrote it.
- Q: Who builds the two stop reasons (part B)? → A: MG-1329 T004, in the same change as the stop itself; T005 and T006 here are proved by its test `backlog.cap_0043.ac01_apply_key_ring_connect` (lead ruling, 2026-12-22).
- Q: Is a name also tried in the proof that a missing rule would be caught? → A: No. Only the address forms are connected to without the rule; a name would be looked up outside this computer.
- Q: Which bypass-form endpoints are tried? → A: `localhost.` (trailing dot), `127.1`, `2130706433`, `0.0.0.0`, `[::ffff:127.0.0.1]`, `127.0.0.1.example.test`, each with the stand-in's port: at least 6.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The pin is certified only by a reply that names it (Priority: P1)

The operator connects with a key from the key ring only (no key file) in a process that has never connected before. The
provider lists two models, the pinned one and another. The connect checks the list, but it does not claim that the pinned
model serves the requests: that is said only after a reply names exactly the pinned model. A reply naming the other model,
or naming none, stops the session with a reason that tells the two apart, and the record never says the pin was confirmed.

**Why this priority**: a connect that certifies the pin from the list alone lets runs be recorded as "pinned model" when
another model (or an unknown one) answered.

**Independent Test**: with a planted key ring, a scripted list of two models and scripted replies (the pin; the other
model; no model), the record says confirmed only in the first case and shows a mismatch or not-reported in the others.

**Acceptance Scenarios**:

1. **Given** a fresh process, a ring-only connect and a list of two models including the pin, **When** the connect
   finishes, **Then** nothing is certified (no call record says "pin held").
2. **Given** the first reply names exactly the pin, **When** it is recorded, **Then** its record says "pin held".
3. **Given** the first reply names the other listed model, **When** it arrives, **Then** the session stops with the
   mismatch reason, the record says "pin not held" with the served id and nothing further is sent.
4. **Given** the first reply names no model, **When** it arrives, **Then** the session stops with the not-reported reason,
   the record says "pin not held" and "model not reported" and nothing further is sent.
5. **Given** a build that certifies the pin from the list, or that accepts any listed model, or treats a missing id as the
   pin, **When** the check runs, **Then** it fails.
6. **Given** a saved audit whose pinned call says "pin held" although its answer named no model, **When** it is exported,
   **Then** the call reads "not proven" and the stored audit is unchanged (FR-010).

---

### User Story 2 - The local plan call cannot bypass the loopback rule (Priority: P2)

The operator runs the local plan call on a fresh project. Without a grant it is refused (exit 8) and nothing connects;
with a grant exactly one call goes to the granted loopback server and the record names that destination. Endpoints that
only look local (a trailing dot, a short or decimal address, the any-address, a mapped address, a look-alike name) are
refused before any connection.

**Why this priority**: the grant and one-call proof exist on main; the missing piece is evidence that a bypassed loopback
rule would be caught.

**Independent Test**: the existing local critique proof plus bypass-form endpoints aimed at the stand-in's port: each is
refused with zero connections; a test-local copy of the rule that accepts every host connects for at least one of them,
which proves the cases would catch a bypass.

**Acceptance Scenarios**:

1. **Given** a fresh project and no grant, **When** the local call runs, **Then** exit 8 with the consent reason and zero
   connections (as on main).
2. **Given** a grant, **When** it runs, **Then** exactly one call, and the record's destination equals the granted origin.
3. **Given** each bypass-form endpoint, **When** it runs with a grant for that form, **Then** exit 7 not-loopback and zero
   connections.
4. **Given** the planted rule that accepts every host, **When** the same forms are tried against it, **Then** at least one
   reaches the stand-in, so the check would fail on a bypassed build.

### Edge Cases

- A ring label with no key, or a malformed label: refused before any request (MG-1329 rules hold).
- The list holds only the pin, or the pin is not listed: today's rules (connect, or `connect.pinned_unavailable`).
- A later reply naming another model after a confirmed one: the session stops with the mismatch reason (MG-1329).
- No pin set: records as today; behaviour unchanged.
- A platform where none of the bypass forms resolves to this machine: the proof fails and names the platform; the list is
  extended, the refusal check is never weakened.
- A local server that is not reachable: exit 7 `studio.provider.unavailable`, nothing recorded (as on main).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The connect's list check MUST NOT certify the pin: no call record and no "pin held" exists before a reply.
- **FR-002**: A call record MUST say "pin held" only when the reply names a served model equal to the pin exactly (no alias or prefix match); a reply
  naming no model MUST record "pin not held" and "model not reported" (today it records "pin held", a false certification).
  A failed call (no answer) keeps today's `pin_held`, and its word is "not reported", never "held".
- **FR-010**: The audit export MUST show for every pinned call one of "held", "not held", "not reported" and "not proven"
  (`pin_status`); an unpinned call has no such field and its export row is unchanged.
- **FR-003**: A reply naming another model MUST stop the session with `connect.served_model_mismatch`; a reply naming no
  model MUST stop it with `connect.served_model_not_reported`.
- **FR-004**: After a stop, nothing MUST be resent or sent to another model or provider; the operator reconnects.
- **FR-005**: A fresh process MUST start with nothing certified whatever an earlier process recorded; earlier records are
  never read back as certification.
- **FR-006**: Unpinned runs MUST record as today. Stored records replay unchanged: an old record with a missing "model
  reported" field reads as reported, as today.
- **FR-007**: The local plan call proof MUST cover: no grant (exit 8, zero connections), a grant (one call, recorded
  destination equal to the granted origin), and bypass-form endpoints (exit 7, zero connections).
- **FR-008**: The bypass proof MUST include a planted always-accept rule showing the cases are sensitive to a bypass.
- **FR-009**: Tests MUST use planted key rings, scripted stand-ins and a loopback stand-in server only; no provider call,
  0 USD; stand-ins never count as real models; keys are planted at run time and never logged.

### Key Entities

- **Certification**: the call record's "pin held" (true only for an exact, reported served id) with "model reported" and
  the served id; "unconfirmed" means no such record yet, "mismatch" a served id other than the pin, "not reported" none.
- **Bypass-form endpoint**: an address that may look local but is not one of the three loopback names the rule accepts.

## Success Criteria *(mandatory)*

- **SC-001**: In 1 of 3 scripted reply cases (the pin) the record says "pin held"; in the other 2 it says "pin not held"
  (with the other served id; with "model not reported"); 0 further sends after either stop.
- **SC-002**: 3 planted faults on the pin (certify from the list, accept any listed model, missing id taken as the pin) are
  each detected.
- **SC-003**: Every bypass-form endpoint (at least 6) is refused with 0 connections; the planted always-accept rule reaches
  the stand-in for at least 1.
- **SC-004**: Without a grant 0 connections; with a grant exactly 1, with the destination recorded.

## Assumptions

- MG-1329 (key-ring connect, served-model refusal) is needed only for the stop and the ring-only case (FR-003, FR-004 and
  the ring part of US1); the certification fix (FR-002) and the bypass proof (US2) can be built before it. This feature
  refines MG-1329's single refusal into mismatch and not-reported.
- "Fresh process" is a new connect flow and session with no state carried over; no earlier record is read back as certification.
- The local plan call is the existing local critique on a project (MG-1459) and the S5a plan call (MG-1196); no new command.
