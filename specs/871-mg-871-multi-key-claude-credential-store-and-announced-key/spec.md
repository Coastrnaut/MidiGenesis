# Feature Specification: Multi-key Claude credential store and announced key rollover

**Feature Branch**: `feat/mg-688-872-keys-roles-probes`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-871. Multi-key Claude credential store and announced key rollover. Owner decision 2026-12-05: Round 6 paid cap combined 491.711733 USD, up to five Claude API keys of 200 USD each, announced next-key rollover. Keys only in Windows secure credential storage; per-key cap (default 200 USD, lower allowed) in a durable budget ledger beside the combined cap; rollover only on own cap or credit-exhausted refusal, never on 429/transient; every rollover announced and recorded (budget ledger + request journal); no automatic resend of uncertain requests; combined cap enforced; offline fallback announced when all keys exhausted; labels only, key material redacted everywhere; no silent switch to another provider. Tests: core.r6_multikey_rollover, core.r6_multikey_caps, core.r6_multikey_no_resend, test_credentials_multikey, governance.r6_multikey_redaction."

## Context

The owner approved (2026-12-05) a Round 6 paid budget with a combined total cap of 491.711733 USD, spread over up to five Claude API keys of at most 200 USD each, and an announced rollover from one key to the next. Today MidiGenesis holds one Claude key in the Windows Credential Manager (MG-169) and, for key-file accounts, switches accounts only when a key is reported unusable (authentication or permission); spend limits stop the call. This feature adds a key ring of up to five labelled Claude keys, each with its own spend cap, kept in secure credential storage, plus a deterministic rollover policy and a durable key-ring budget ledger. It is the credential and policy layer only; the commands and the panel that manage the ring are MG-872. Paid runs wait on MG-871 and MG-872; this feature itself makes no provider call (tests use in-process doubles and fake keys only).

## Clarifications

### Session 2026-12-06

- Q: What triggers a rollover? → A: Exactly two triggers: the active key cannot cover the next request's worst-case reservation within its own cap, or the provider answers a sent request with a credit-exhausted refusal (billing error / spend limit). A rate limit (HTTP 429), overload, timeout, network error, server error or any other failure never rolls over and keeps the existing retry and backoff rules.
- Q: Is the request that met a credit-exhausted refusal sent again on the next key? → A: No. Nothing is ever resent automatically, on the old or the new key. The refused request ends with its failure; the next request the person (or the script) starts uses the new key. An uncertain request (sent, no answer) is likewise never resent, and it does not roll over.
- Q: What is the combined cap and how is it counted? → A: 491.711733 USD (491711733 micro-USD), counted over the spend of every key ever in the ring, removed keys included. When the combined cap or every key's own cap is reached, paid work stops with the usual announced offline fallback.
- Q: Which identifiers may be shown or logged? → A: Only the key label (1..32 printable characters chosen by the person, never key text) and the amounts. Key material never appears in the workspace, the key-ring ledger, the request journal, logs, notices, test evidence or the portable archive.
- Q: Which provider calls do the tests make, and does this feature contact a provider or change offline behaviour? → A: None beyond in-process provider doubles; zero outbound connections in every test; 0 USD; offline default unchanged. One provider (Claude), several keys: a rollover never switches to another provider.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Announced rollover on a key's own cap or a credit-exhausted refusal (Priority: P1)

A person runs paid Claude work with three keys in the ring. When the active key has spent its cap, or Claude refuses a request because the key's credit is used up, the studio moves to the next key that still has cap left, tells the person which key it left, which key it moved to and why, and records the move.

**Why this priority**: The owner decision rests on the rollover being announced and limited to these two triggers; anything else is a silent switch.

**Independent Test**: `core.r6_multikey_rollover` (in process, scripted provider double, fake labels, no network).

**Acceptance Scenarios**:

1. **Given** keys `k1` (cap 200 USD, spent 199.99 USD) and `k2` (cap 200 USD, spent 0) with `k1` active, **When** a request whose worst-case reservation is 0.05 USD is started, **Then** before it is sent the active key becomes `k2`, one rollover notice names `k1`, `k2` and reason `key_cap_reached`, the request is sent once on `k2`, and the key-ring ledger and the request journal each gain exactly one rollover entry.
2. **Given** `k1` active with cap left, **When** the provider answers a sent request with a credit-exhausted refusal, **Then** the request ends with that failure (not resent), `k1` is marked exhausted, the active key becomes `k2` with reason `credit_exhausted`, one notice is shown and exactly one ledger and one journal rollover entry are written.
3. **Given** `k1` active, **When** the provider answers HTTP 429 (rate limited), **Then** no rollover happens, `k1` stays active, no rollover entry is written and the failure is reported as a rate limit.
4. **Given** `k1` active, **When** a request times out, fails on the network, meets an overload or a server error, **Then** no rollover happens and no rollover entry is written.
5. **Given** a rollover entry, **When** the ledger or journal is read, **Then** it holds the from label, the to label, the reason, the spent amount per key and the UTC time, and no key text.

---

### User Story 2 - Per-key caps and the combined cap stop paid work, with an announced offline fallback (Priority: P1)

The person relies on the 200 USD per-key caps and the 491.711733 USD combined cap holding across keys, sessions and restarts.

**Why this priority**: Spend limits are a hard owner rule; a cap that does not survive a restart or that is counted per key only can overspend.

**Independent Test**: `core.r6_multikey_caps`.

**Acceptance Scenarios**:

1. **Given** a key added without a cap, **When** the ring is read, **Then** its cap is 200 USD; **Given** a cap request above 200 USD, **When** it is applied without the owner flag, **Then** it is refused (`keyring.cap_above_default`); a cap of 0 or below is refused (`keyring.cap_invalid`).
2. **Given** combined spend 491.70 USD and a request with worst case 0.05 USD, **When** it is started, **Then** it is refused before sending with `keyring.combined_cap` (spend limit), an offline fallback notice is shown, and the combined spend never exceeds 491.711733 USD.
3. **Given** every key at its own cap, **When** a request is started, **Then** it is refused before sending with `keyring.all_keys_exhausted` and an announced offline fallback; no other provider is used.
4. **Given** spend recorded on two keys, **When** the ledger is saved and loaded again (a restart), **Then** spent, reserved, caps, active key, exhausted marks and the rollover log are unchanged; a damaged ledger file is refused (`keyring.ledger_corrupt`), never silently reset to zero spend.
5. **Given** a key removed from the ring, **When** the combined spend is computed, **Then** the removed key's spend still counts.
6. **Given** a sixth key, **When** it is added, **Then** it is refused (`keyring.too_many_keys`); a duplicate label is refused (`keyring.duplicate_label`).

---

### User Story 3 - No automatic resend of an uncertain request (Priority: P1)

A request is sent and no answer arrives (uncertain delivery). The studio never sends it again by itself, on the same key or after a rollover; its reservation stays held until the person resolves it.

**Why this priority**: An automatic resend can double-charge; the constitution forbids it.

**Independent Test**: `core.r6_multikey_no_resend`.

**Acceptance Scenarios**:

1. **Given** a provider double that delivers and then reports no answer, **When** one request runs, **Then** the provider is called exactly once, the result is `uncertain`, the worst-case reservation stays charged to the active key and no rollover happens.
2. **Given** an uncertain request followed by a credit-exhausted refusal on the next request, **When** the rollover happens, **Then** the provider call count equals the number of requests started (no resend of the uncertain one on the new key).

---

### User Story 4 - Keys only in secure credential storage, redacted everywhere (Priority: P1)

The person's keys live only in Windows secure credential storage, one entry per label; nothing else stores or prints them.

**Why this priority**: Leaked keys are a direct financial and security risk.

**Independent Test**: `test_credentials_multikey` (Windows credential storage under an isolated test target prefix with fake keys, cleaned up afterwards) and `governance.r6_multikey_redaction` (planted-key scan).

**Acceptance Scenarios**:

1. **Given** an isolated test target prefix, **When** three fake keys are stored under three labels, read back and one removed, **Then** each label resolves to its own key, the removed one is gone from storage, and no entry outside the test prefix is created or touched.
2. **Given** a key that fails the shape check (too short, spaces, control characters), **When** it is stored, **Then** it is refused with the existing credential codes and nothing is stored.
3. **Given** planted fake keys used through a scripted rollover, credit-exhausted refusal, uncertain request and cap stop, **When** the key-ring ledger file, the request journal, every notice, every log and failure text and a portable archive export of the workspace are scanned, **Then** no planted key (nor any 8-character run of one) appears.

### Edge Cases

- One key only: reaching its cap or a credit refusal stops paid work with an announced offline fallback (no rollover target).
- The next key in order is exhausted or at cap: it is skipped; order is the ring order, starting after the active key and wrapping once.
- Reported cost unknown: the worst-case reservation stays charged (never estimated down).
- A reported cost above the reservation (overrun) is charged in full and marked as an overrun.
- The credential for the next key is missing from storage: that key is skipped with a notice naming its label; if none is left, the announced offline fallback.
- Ledger write failure: paid work pauses (the request is not sent) and the failure is reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The key ring MUST hold at most 5 Claude keys, each identified by a unique label of 1..32 characters from `A-Z a-z 0-9 . _ -` that does not start with `sk-` (so a pasted key is never accepted as a label; `keyring.bad_label`).
- **FR-002**: Key material MUST be stored only in Windows secure credential storage, one generic credential per label under the target prefix `MidiGenesis/claude-api-key/ring/`; tests MUST use a separate isolated test prefix and fake keys only.
- **FR-003**: Every key MUST have its own spend cap; the default is 200 USD; a lower positive cap is allowed; a cap above 200 USD MUST be refused unless the owner flag is given.
- **FR-004**: The combined cap MUST be 491.711733 USD by default and MUST be enforced across all keys, removed keys included; this feature never raises it.
- **FR-005**: Before every paid request the worst-case cost MUST be reserved against the active key and the combined cap in the durable key-ring ledger; the request MUST NOT be sent if the reservation cannot be written.
- **FR-006**: The active key MUST roll over to the next key with remaining cap ONLY when (a) the active key cannot cover the worst-case reservation within its own cap or (b) a sent request meets a credit-exhausted refusal. Rate limits, overload, timeouts, network, server and every other failure MUST NOT roll over.
- **FR-007**: Every rollover MUST be announced to the person (a notice: from label, to label, reason, spent per key) and recorded once in the key-ring ledger and once in the request journal with the UTC time; a rollover is never silent.
- **FR-008**: No request MUST ever be resent automatically: not after a credit-exhausted refusal, not after an uncertain delivery, not on the new key after a rollover.
- **FR-009**: When the combined cap is reached or every key is at its cap or exhausted, paid work MUST stop before sending with a spend-limit failure and the announced offline fallback; the studio MUST NOT switch to another provider.
- **FR-010**: The rollover decision logic MUST be pure and live in the Qt-free core (no network, no Windows calls); the credential storage stays in the existing secure credential layer.
- **FR-011**: The key-ring ledger MUST survive restarts: spent, reserved, caps, active key, exhausted marks and the rollover log are written atomically and a damaged file is refused, never reset.
- **FR-012**: Key labels and amounts MUST be the only key identifiers shown or logged; every failure, notice and log text MUST pass the existing redaction, and the ledger, the journal, the workspace and the portable archive MUST NOT contain key material.
- **FR-013**: Removing a key MUST delete its credential and keep its spend history in the ledger; removing the active key makes the next usable key active with an announced `key_removed` record (a person action, not an automatic rollover).

### Key Entities

- **Key ring entry**: label, cap (micro-USD), spent (micro-USD), reserved (micro-USD), exhausted mark, removed mark, order position. No key text.
- **Key-ring ledger**: entries, active label, combined cap, rollover log; durable, outside the workspace and the portable archive.
- **Rollover record**: UTC time, from label, to label (empty when paid work stopped), reason (automatic: `key_cap_reached`, `credit_exhausted`; stops: `all_keys_exhausted`, `combined_cap`; person action: `key_removed`), spent per key.
- **Rollover notice**: the person-facing text of a rollover record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the scripted scenarios, 100% of rollovers happen on exactly the two triggers and 0 on rate limit, overload, timeout, network or server failures.
- **SC-002**: Every rollover produces exactly 1 notice, 1 ledger entry and 1 journal entry.
- **SC-003**: Provider calls equal requests started in every scripted run (0 automatic resends).
- **SC-004**: Combined spend never exceeds 491.711733 USD and no key's spend exceeds its cap except a reported overrun on the last allowed request.
- **SC-005**: The planted-key scan finds 0 occurrences of key material in the ledger, journal, notices, logs and the portable archive.
- **SC-006**: The five named tests pass.

## Assumptions

- The rollover order is the order keys were added (ring order); the person can reorder only by removing and re-adding (MG-872 manages the ring).
- The worst-case cost of a request is computed by the caller's existing budget reservation step (MG-485 provider budget ledger) and handed to the key ring; the ring reserves exactly that amount. An unknown worst case means the request is refused as not reservable (`keyring.unreservable`).
- The owner flag that allows a per-key cap above 200 USD is a separate explicit option of MG-872; this feature only enforces the rule.
- MG-872 provides the CLI commands and panel; MG-871 provides the store, ledger, policy and the provider decorator they use.
