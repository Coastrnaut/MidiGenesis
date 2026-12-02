# Feature Specification: MG-585 Online-offer default policy

**Feature Branch**: `585-mg-585-online-offer-default-policy` (worked on the agent worktree branch)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-585 Online-offer default policy: Owner amendment 2026-12-01: the app offers AI generation
first and connects only after the person accepts and consents; visible offline fallback; update constitution, CLAUDE.md,
privacy docs and offline probes. Define prioritized user journeys, functional and nonfunctional requirements, non-goals,
error states, data ownership and acceptance: Zero outbound connections before acceptance (probe); fallback always
announced; no silent remote-to-remote switch. Preserve existing functionality and approved Round 3 decisions."

**Divergences recorded at specification time**

- The ledger binder (`scripts/speckit_feature.py`) does not know Round 4 IDs yet because the MG-582 bootstrap runs in
  parallel; this directory was created by the specify workflow with the plan's number and slug.
- CLAUDE.md already carries the owner amendment ("Owner amendment 2026-12-01 (Round 4, MG-585)") and is owned by the
  lead; this feature does not edit it. The constitution, the privacy and provider guides and the offline probe are
  updated here.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (owner rule "work autonomously"); no owner approval is
claimed for any of them.

- Q: Does a stored "AI accepted" choice plus a persistent consent grant let the studio connect by itself on the next
  launch? → A: No. Each session starts with contact refused; the person starts the connection (one action) in that
  session. Reason: Round 3 rule "reopening cannot trigger requests" and CLAUDE.md "do not automatically contact
  providers on reopen".
- Q: May the studio switch automatically from a remote provider to a loopback local provider (or the reverse)? → A: No.
  The only automatic transition is to offline, with an announcement; any provider change (remote or loopback) needs an
  explicit person's choice and the consent that provider requires. Stricter than "no remote-to-remote" and reversible.
- Q: How is "zero outbound connections before acceptance" demonstrated on a launched studio? → A: The studio gains a
  smoke flag `--smoke-offer-pending` that starts the window with the online offer pending (not accepted), prints the
  policy state line and stays up 1.5 s; `scripts/offline_probe.py pre-acceptance --studio EXE` runs it under the
  observer and the proxy sink and passes only with 0 non-loopback endpoints and 0 proxy attempts. Registered in CTest
  as `release.offline_pre_acceptance`.
- Q: How often is a fallback announced when the same failure repeats? → A: Exactly once per transition into offline
  (a repeated identical trigger while already offline produces no new announcement; a new reason does).
- Q: Where and how is the person's choice stored? → A: Per-user settings key `ai/onlineOffer/choice` with text values
  `undecided`, `ai`, `offline`; missing, unknown or damaged values read as `undecided`. No provider name, key or prompt
  text is stored with it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - AI is offered first, nothing is contacted before I accept (Priority: P1)

A person starts the studio for the first time. The studio offers AI generation as the recommended way to compose and
an offline way next to it. Until the person accepts the AI offer (and gives the cloud consent a remote provider needs),
the studio opens no outbound connection of any kind.

**Why this priority**: This is the owner's amended default and its central safeguard; every later Round 4 feature
(start screen, Claude connect, local detection) builds on it.

**Independent Test**: Launch the studio under the offline probe with the offer pending (not accepted) and confirm zero
non-loopback endpoints and zero proxy attempts; exercise the policy object's decision table with no acceptance.

**Acceptance Scenarios**:

1. **Given** a fresh user profile, **When** the studio starts, **Then** the default mode is "offer AI" and the policy
   reports that no provider may be contacted.
2. **Given** the offer is shown and not answered, **When** the studio runs, **Then** the offline probe records zero
   outbound connections.
3. **Given** the person accepts AI for a remote provider without recorded cloud consent, **When** contact is checked,
   **Then** contact is refused with a typed reason (consent missing).
4. **Given** the person accepted and consent is recorded for provider P, **When** contact with P is checked, **Then**
   contact is allowed.

---

### User Story 2 - The offline fallback is always announced (Priority: P1)

When AI cannot be used (the person declines, the connection fails, the provider refuses, consent is revoked), the studio
continues offline and says so in words, naming the reason. It never switches to offline silently.

**Why this priority**: Owner safeguard "the offline fallback always announced"; it keeps the person in control and
informed.

**Independent Test**: For every fallback trigger the policy returns an announcement with a non-empty message and
reason; the policy refuses to report the offline state as current until the announcement has been produced.

**Acceptance Scenarios**:

1. **Given** AI was accepted, **When** the connection fails, **Then** the mode becomes offline fallback and an
   announcement names the reason and how to retry.
2. **Given** the offer is pending, **When** the person chooses offline, **Then** the mode becomes offline and the
   announcement says the studio composes offline and AI can be enabled later.
3. **Given** any fallback, **When** the announcement is inspected, **Then** it never contains a key, an e-mail address
   or prompt text.

---

### User Story 3 - No silent switch to another remote provider; no automatic resend (Priority: P1)

If the chosen remote provider fails, the studio never moves the work to a different remote provider on its own, and it
never resends a request whose outcome is uncertain.

**Why this priority**: Owner safeguards kept from Round 3 (MG-493 failover, MG-494 crash-resume).

**Independent Test**: The policy refuses a remote-to-remote switch unless it is an explicit person's choice with
consent recorded for the new provider; uncertain requests are never eligible for automatic resend.

**Acceptance Scenarios**:

1. **Given** Claude is connected, **When** a switch to another remote provider is requested automatically, **Then**
   it is refused (typed reason) and the fallback is offline with an announcement.
2. **Given** Claude is connected, **When** the person explicitly chooses another remote provider with its consent
   recorded, **Then** the switch is allowed.
3. **Given** a request was dispatched and its outcome is uncertain, **When** resend eligibility is checked, **Then**
   automatic resend is refused; an explicit person's resend remains possible.

---

### User Story 4 - My choice is remembered per user (Priority: P2)

The person's answer to the offer (AI accepted, offline chosen, or not yet answered) is stored per user and survives a
restart. Reopening the studio never contacts a provider on its own, even after AI was accepted earlier: the stored
choice only selects what is offered and preselected.

**Why this priority**: Avoids nagging and keeps "reopening cannot trigger requests" (Round 3 rule).

**Independent Test**: Round-trip the stored choice text; damaged or unknown values read as "not answered" (offer
again, contact nothing).

**Acceptance Scenarios**:

1. **Given** the person chose offline, **When** the studio restarts, **Then** the stored choice is offline and no
   connection is opened.
2. **Given** the person accepted AI earlier, **When** the studio restarts, **Then** the stored choice is "AI accepted"
   but the policy still reports no contact until the person (re)starts a connection in this session.
3. **Given** a damaged stored value, **When** it is read, **Then** the choice is "not answered" (fail closed).

---

### User Story 5 - Documents and probes say the new rule (Priority: P2)

The constitution, privacy guide, provider operations guide and AI composer guide describe "AI offered first, no
connection before acceptance, announced offline fallback" instead of "offline forever by default"; the offline probe
checks "no outbound connection before acceptance" on a launched studio.

**Why this priority**: Governance and user documentation must not contradict the shipped default.

**Independent Test**: A docs checker finds the amended statements and finds no remaining "offline is default" claim in
the four documents; the probe's pre-acceptance mode runs in CTest against the built studio.

**Acceptance Scenarios**:

1. **Given** the amended constitution, **When** its version line is read, **Then** the version is bumped (MINOR) with
   a dated amendment note.
2. **Given** the built studio, **When** the probe's pre-acceptance check runs, **Then** it reports zero outbound
   connections and zero proxy attempts with the offer pending.

### Edge Cases

- The person accepts AI, then revokes consent: contact becomes refused immediately and the fallback is announced.
- The person asks for AI but no provider is configured (no key, no local server): nothing is contacted; the studio
  falls back offline with the `not_configured` announcement (fallback from the offer itself, analyze/implement note).
- A loopback local server (LM Studio) is the chosen provider: loopback is not "outbound"; contact still requires
  acceptance of the AI offer (and loopback consent when the MG-486 policy says "require").
- A fallback is triggered twice in a row with the same reason: one announcement per transition (no duplicate spam),
  never zero.
- An automatic move from a remote provider to a loopback local server is requested: refused like a remote-to-remote
  switch; the studio falls back offline with an announcement.
- Smoke runs (`--smoke-test`) and automated tests never accept the offer.
- The stored choice exists but the consent record was deleted: contact refused (consent missing).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The default mode for a person with no stored choice MUST be "offer AI" (AI recommended, offline
  available), replacing the "offline only" default.
- **FR-002**: The studio MUST open zero outbound (non-loopback) connections and zero proxy connections before the
  person accepts the AI offer, demonstrated by the offline probe on a launched studio.
- **FR-003**: Contact with a provider MUST be allowed only when (a) the offer was accepted in this session, (b) the
  provider is the one the person chose, and (c) the consent the MG-486 rule requires for that provider is recorded.
  Each refusal MUST carry a typed reason.
- **FR-004**: Every transition to offline (declined, connection failed, provider refused, consent revoked, remote
  switch refused) MUST produce an announcement with a reason id, a plain-language message and a retry hint; the offline
  state MUST NOT be reported current without one.
- **FR-005**: An automatic switch from one remote provider to another MUST be refused; a switch MUST require an
  explicit person's choice and recorded consent for the new provider. The same applies to any automatic switch between
  a remote and a loopback provider: the only automatic transition is to offline, announced.
- **FR-004a**: A repeated identical fallback trigger while already offline MUST NOT produce a new announcement; a
  transition into offline always produces exactly one.
- **FR-006**: Requests with an uncertain outcome MUST NOT be eligible for automatic resend.
- **FR-007**: The person's choice MUST be stored per user as text (settings key `ai/onlineOffer/choice`: `undecided`,
  `ai`, `offline`) and read back fail closed (unknown or damaged -> `undecided`); reading a stored `ai` MUST NOT by
  itself allow contact: every session starts with contact refused until the person starts a connection.
- **FR-008**: The policy object MUST live in the Qt-free, network-free core so the core-only build tests it.
- **FR-009**: The constitution MUST be amended (MINOR version bump, dated rationale) to state the online-offer default
  and the kept safeguards; the privacy, provider operations and AI composer guides MUST be updated accordingly.
- **FR-010**: The offline probe MUST gain a pre-acceptance check that launches the studio with the offer pending
  (`--smoke-offer-pending`) and verifies zero outbound connections and zero proxy attempts; the existing selftest,
  negative tests and release smoke MUST keep passing.
- **FR-011**: Announcements and stored choices MUST contain no secrets, e-mail addresses or prompt text.
- **FR-012**: Existing provider behaviour (MG-171 consent, MG-486 consent rule, MG-493 failover pause choices, MG-494
  no automatic resend) MUST be preserved unchanged.

### Key Entities

- **Offer choice**: the person's stored answer: not answered, AI accepted, offline chosen.
- **Online-offer session state**: offered, accepted (provider chosen), connected, offline (chosen), offline fallback
  (with reason).
- **Fallback announcement**: reason id, message, retry hint, provider name (no secrets).
- **Contact decision**: allowed or refused with a typed reason (not accepted, consent missing, provider mismatch,
  offline).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the offer pending, a launched studio opens 0 outbound connections and 0 proxy connections.
- **SC-002**: 100% of fallback triggers in the decision table produce a non-empty announcement.
- **SC-003**: 0 automatic remote-to-remote switches are allowed in the decision table; 0 uncertain requests are
  eligible for automatic resend.
- **SC-004**: The four documents contain the amended rule and 0 remaining "offline is default" claims.
- **SC-005**: All prior offline probe checks and consent/failover tests pass unchanged.

## Assumptions

- Loopback (this computer) connections are not "outbound"; the probe keeps allowing loopback (MG-297 rule) while the
  loopback consent rule (MG-486) still applies to contacting a local server.
- The start screen (MG-586) is the first surface that presents the offer; connect flows (MG-587..591) consume this
  policy. Until they land, the studio's existing provider paths keep their consent gates and only read the policy.
- The policy records the choice; it never performs I/O. The Qt layer stores the choice text in per-user settings.
- CLAUDE.md is already amended by the owner/lead; this feature does not edit it (divergence from the plan's wording).
- No real provider is contacted by any test; mocks are labelled as mocks.
- This feature adds no new interactive surface; keyboard and screen-reader access of the offer is a requirement of the
  surface that presents it (MG-586 start screen). The policy never mutates the song, so track/chord/note locks and
  revision checks are unaffected; the stored choice is a per-user preference, not workspace data.

## Non-goals

- Implementing the Claude key paste flow, LM Studio detection, status display or key management (MG-587..591).
- Changing the consent dialog, the budget pipeline or the failover pause choices.
- Automatic provider selection or any automatic contact on start or reopen.
