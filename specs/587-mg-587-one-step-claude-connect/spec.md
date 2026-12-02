# Feature Specification: MG-587 One-step Claude connect

**Feature Branch**: `587-mg-587-one-step-claude-connect`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-587 One-step Claude connect: Paste an API key: validate it against the models list, store it in Windows Credential Manager, record consent, select the newest Opus and connect. Key never shown, logged or stored in the workspace; invalid key gives a clear typed error; connect succeeds with one paste and one confirm. Owner decisions 2026-12-01: 'just provide the api key and its connected'; model = 'Best available (Opus)', the newest Opus the key can use, never a hard-coded id."

**Divergence note**: `scripts/speckit_feature.py` reads the ledger, which does not list Round 4 IDs yet (the lead records them). This directory was created by the speckit-specify skill with the plan's prompt (docs/round4/round4-plan.md, MG-587) instead of the binder.

## Clarifications

### Session 2026-12-01

Answered autonomously with the recommended documented default (owner rule "work autonomously"; every answer is
reversible and none is an owner approval).

- Q: How does Connect reach the provider when the studio's network mode is offline? → A: The check uses a
  request-scoped approved-remote setting that admits only the official Claude origin; on success the persisted network
  settings switch to approved-remote and gain the official origin in the allowlist (existing entries and local
  profiles kept). A failed connect changes nothing.
- Q: Is the recorded consent for this session only or persistent? → A: Persistent (the person connected on purpose;
  revocable through the existing consent controls), for the official destination and the selected model.
- Q: Where does the network check run relative to the window? → A: The model-list check runs off the window thread
  and is cancellable; storing the key, recording consent and writing the profile run afterwards on the window thread.
- Q: When no Opus is listed and the person accepts the offered model, is the model list requested again? → A: No: the
  already validated outcome is committed; no second request; the key stays only in the masked field until then.
- Q: How many models are read per page and how many pages at most? → A: 1000 per page (the documented maximum), at
  most 10 pages; beyond that the check fails with a "malformed response" error instead of guessing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Connect Claude with one paste and one confirm (Priority: P1)

A musician who has a Claude API key opens "Connect Claude", pastes the key into the single field, reads the short
consent statement (what leaves the computer, where it goes, that the provider bills the account) and presses Connect.
The studio checks the key with the provider's own model list, keeps the key in the Windows Credential Manager, records
the consent, chooses the newest Opus model the key can use and shows "Connected: <model name>". No model id, endpoint,
limit or other parameter is typed by the person.

**Why this priority**: This is the owner's decision ("just provide the api key and its connected") and the entry point
the Round 4 start screen (MG-585/586) calls.

**Independent Test**: With a scripted mock provider (labelled mock) that lists several models including two Opus
models, paste a fake key and confirm: the newest Opus is selected, the key is in the credential store only, consent is
recorded, the Claude provider profile and settings point at that model, and the status reads "Connected: ...".

**Acceptance Scenarios**:

1. **Given** no Claude connection, **When** the person pastes a valid key and presses Connect, **Then** exactly one
   connect attempt runs and ends with "Connected: <display name>" and the selected model is the newest Opus by the
   provider's own release date and ordering.
2. **Given** the provider's list spans several pages, **When** the person connects, **Then** every page (up to a bound)
   is read before the model is chosen.
3. **Given** a previous Claude connection, **When** the person connects with a new key, **Then** the stored key, the
   profile and the selected model are replaced, and nothing else in the provider settings is lost.

---

### User Story 2 - Clear, typed errors (Priority: P1)

When something goes wrong the person sees one clear sentence that says what happened and what to do, and the key is
never repeated back. Distinct outcomes: the text is not shaped like a key, the key was rejected (invalid key), the key
has no access to models, the provider could not be reached (network or TLS), the provider is rate limiting or
overloaded (try again later), the response could not be understood, and no Opus model is available.

**Why this priority**: A failed connect must never leave a half-configured provider, a stored bad key or recorded
consent, and must explain itself.

**Independent Test**: For each failure the scripted mock returns the matching response; the connect result carries
the matching error kind, the message names no key text, nothing was stored and no consent was recorded.

**Acceptance Scenarios**:

1. **Given** a rejected key (authentication error), **When** the person connects, **Then** the error is "invalid key",
   the key is not stored, and consent is not recorded.
2. **Given** a key with no permission, **When** the person connects, **Then** the error is "no access".
3. **Given** the provider is unreachable, rate limiting or overloaded, **When** the person connects, **Then** the error
   is "network" or "rate limited" with advice to retry later; nothing is retried automatically.
4. **Given** the text pasted is empty, has spaces or is too short, **When** the person presses Connect, **Then** the
   error is "key format" and nothing is sent.

---

### User Story 3 - No Opus available: offer the best available model (Priority: P2)

If the key can list models but none of them is an Opus model, the studio says so plainly and offers the best
available model (the newest model of the highest available line), which the person can accept with one more confirm
or decline.

**Why this priority**: Keeps the one-step promise honest: never silently connect to a different model than promised.

**Independent Test**: Mock list without Opus: the result is "no Opus available" naming the offered model; nothing is
stored until the person accepts; accepting connects to the offered model and the status says it is not Opus.

**Acceptance Scenarios**:

1. **Given** a list with only Sonnet and Haiku models, **When** the person connects, **Then** the outcome is
   "no Opus available; best available: <Sonnet model>" and nothing is stored yet.
2. **Given** that offer, **When** the person accepts it, **Then** the connection completes with the offered model.
3. **Given** an empty model list, **When** the person connects, **Then** the error is "no models available".

### Edge Cases

- The key text is pasted with surrounding whitespace or a trailing newline: it is trimmed before use.
- The person cancels during the check: nothing is stored or recorded; the in-flight request is cancelled.
- The network mode is offline: pressing Connect with the consent statement accepted is the explicit opt-in for the
  official Claude endpoint only (the official HTTPS origin allowlisted); other hosts stay refused.
- A model entry lacks `created_at` or has an epoch date: the provider's own list order decides among equals.
- `line` is present but null: the model is not treated as Opus (no guessing from the id when the provider says no line).
  Older responses without a `line` field fall back to the display name.
- Deprecated models are only chosen when no active model of the same line exists.
- The list pagination never ends (provider misbehaviour): reading stops at a fixed page bound with a clear error.
- The credential store write fails: the connection is not reported as connected, consent is not recorded, and the
  error says the key could not be saved securely.
- An error body echoes the key: the displayed and logged message is redacted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer a "Connect Claude" dialog with exactly one input (the API key, masked, never
  echoed), a consent statement, and one Connect button (plus Cancel/close).
- **FR-002**: Connect MUST check the key's shape locally first and send nothing when the shape is invalid.
- **FR-003**: Connect MUST validate the key by reading the provider's official model list, every page up to a fixed
  bound, through the existing guarded provider transport (TLS verification, official-origin allowlist, no redirects,
  bounded time and size, cancellable).
- **FR-004**: The model MUST be chosen from the list, never from a built-in id: the newest active Opus model by the
  provider's release date, ties and missing dates resolved by the provider's own list order.
- **FR-005**: When no Opus is listed, the result MUST say so and offer the best available model (line rank
  Opus > Sonnet > Haiku > other, then newest); it MUST NOT connect until the person accepts the offer.
- **FR-006**: Only after a successful validation and selection, the key MUST be written to the Windows Credential
  Manager through the existing credential store, and only there.
- **FR-007**: After the key is stored, the consent MUST be recorded persistently (revocable) for the official destination and the
  selected model, with the data categories and cost note shown in the dialog.
- **FR-008**: The Claude provider profile and provider settings MUST be created or updated (provider = Claude, the
  selected model, official endpoint); other settings MUST be preserved.
- **FR-009**: On success the dialog MUST show "Connected: <model display name>" (and the model id in the details).
- **FR-010**: Failures MUST be typed: key format, invalid key, no access, network, rate limited, provider error,
  malformed response, no Opus (with offer), no models, store failed, cancelled, consent missing.
- **FR-011**: The key MUST never appear in any message, log line, settings file, consent record, profile,
  workspace file or exception text; any echoed text is redacted.
- **FR-012**: A failed connect MUST leave the previous provider state unchanged (no partial writes).
- **FR-013**: No automatic retry and no automatic provider contact outside the person's Connect press.
- **FR-014**: The connect flow MUST be reachable from other features through a core `ClaudeConnector` (Qt-free logic)
  and a GUI `ConnectClaudeDialog`, without depending on the start screen.
- **FR-016**: On success the persisted network settings MUST admit the official Claude origin (approved-remote mode,
  allowlist entry added, nothing removed); the check itself uses a request-scoped setting admitting only that origin.
- **FR-017**: The model-list check MUST run off the window thread and be cancellable; the commit steps (key, consent,
  profile, settings) run on the window thread in that order and stop at the first failure.
- **FR-015**: The dialog MUST be fully usable by keyboard and expose accessible names for the key field, consent text,
  Connect button and status.

### Non-functional Requirements

- **NFR-001**: The core connect logic links no Qt and no network library.
- **NFR-002**: Every path is covered by tests against a scripted mock transport labelled as mock; no real provider call
  is made by any test (the real check is MG-606).
- **NFR-003**: The connect check is bounded: at most 10 pages of up to 1000 models, each within the model-list timeout.

### Non-goals

- Choosing among models in this dialog (MG-588 exposes overrides in Advanced settings).
- Key rotation, removal and multiple keys (MG-591).
- Local model detection (MG-589) and the start screen (MG-585/586).
- Any real provider request in tests.

### Key Entities

- **Listed model**: id, display name, release date, lifecycle, line, context and output limits, capabilities.
- **Model selection**: chosen model, whether it is Opus, why it was chosen, alternative offered.
- **Connect outcome**: connected or failed, error kind and message (redacted), selected model.
- **Consent record**: destination, provider, model, data categories, cost note; no secret.
- **Provider profile**: existing MG-483 profile (kind Claude, official origin, model), no secret.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A person connects with one paste and one confirm (two actions) in 100% of scripted success paths.
- **SC-002**: Each of the 12 typed outcomes is produced by its scripted scenario and shows a distinct message.
- **SC-003**: The key text appears 0 times in captured log output, the settings file, the consent file, the profile
  JSON and every file in a temporary workspace directory after success and after every failure path.
- **SC-004**: 0 network requests are made when the key shape is invalid, consent is not accepted, or the person cancels
  before the check.
- **SC-005**: For lists that include Opus models, the newest Opus is selected in 100% of fixtures, including
  out-of-order and multi-page lists.

## Assumptions

- The official model list endpoint and its fields (`id`, `display_name`, `created_at`, `lifecycle`, `line`,
  `max_input_tokens`, `max_tokens`, `capabilities`, `has_more`, `last_id`) are as documented on the official API
  reference (read 2026-12-01); a missing field degrades gracefully.
- Pressing Connect with the consent statement visible is the explicit acceptance; the dialog states that the key is
  sent to the official Claude API to check it.
- The validation request uses the existing pinned API version header and bearer authorization as the Messages adapter.
- Workspace files are not written by this feature; the security check scans a temporary workspace directory anyway.
- Dependency MG-586 (start screen) is built in parallel and calls this flow through the seam above.
