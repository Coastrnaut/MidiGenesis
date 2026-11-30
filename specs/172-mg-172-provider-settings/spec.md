# Feature Specification: MG-172 Provider settings

**Feature Branch**: `main` (spec directory `172-mg-172-provider-settings`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-172 Provider settings: Qt model manager selects provider, model ID, endpoint, capability and limits. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Offline default, no hardcoded model version, secure profile migration. Use existing MidiGenesis code and preserve historical gates." Lead assignment adds: API key entry stored only through the MG-169 credential store; local-profile UI (MG-170); wiring the MG-171 consent dialog into provider-backed studio workflows; an optional, validated `anthropic-workspace-id` setting sent by the Claude adapter only when configured (deferred here by MG-168).

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. Genuine owner blockers recorded: enabling any provider, supplying a
real key and any spending are owner decisions; the real Claude call stays MG-181 (owner-blocked).

- Q: What does migration treat as a secret? → A: Any value in the legacy or provider settings groups whose key name contains `key`, `token`, `secret` or `password`, plus any value that the MG-169 redaction rule recognises as key-like (for example `sk-ant-...`). A valid one is moved to the credential store only when the store holds no key yet (an existing stored key is never overwritten); every such value is erased from the settings file regardless.
- Q: How is "no hardcoded model version" demonstrated? → A: A test scans product sources (`src/`, `include/`) for Claude model id patterns (`claude-` followed by a family name and a version digit) and requires zero hits; the default provider settings have an empty model id and an empty model blocks requests with `claude.model_missing` / a gate reason.
- Q: Which provider does the studio's "plan with a model" action use? → A: The provider selected in the Models panel. Offline disables it; local compatible keeps the MG-117 manifest approval gate; Claude requires network mode, allowlisted host, model, stored key and consent, each refused with a specific reason before any connection.
- Q: What does the consent prompt offer and record? → A: The MG-171 dialog (session pre-selected, Deny default) via a replaceable prompter; the answer is recorded in the studio's `ConsentStore`; the consent request carries the configured output-token and per-session request limits.
- Q: Can the Claude endpoint be edited? → A: Yes; an empty field means the official API origin. The networking policy (offline default, HTTPS allowlist) still decides at send time; the panel shows the policy decision for the current value.

### Amendment 2026-11-30 (owner decision)

- Q: What does the Models panel add for key files? → A: owner decision 2026-11-30: git-ignored key file as an explicit key source; failover only for unusable keys, never for usage limits. The panel gains a key-file path field with "Load key file..." and "Stop using key file", an account list (e-mail and masked key, plus "Credential Manager key" when one is stored), the active account, a "Switch account" action, account notices, and add/edit fields (e-mail, masked key) with "Save to key file" and "Save to Credential Manager". The path and the explicitly selected e-mail are persisted under `providers/claude/keyFile` and `providers/claude/account`; both are known schema keys, so the MG-172 migration never erases them. Startup loads the configured file and selects the first account automatically unless an explicit selection is stored. Precedence and the failover policy are specified in MG-169 (amendment).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose a model provider deliberately (Priority: P1)

A user opens the Models panel and chooses which provider MidiGenesis may use for assisted planning:
Offline (default), a local OpenAI-compatible server, or Claude through the official API. For the chosen
provider they type the model identifier, see (and for compatible servers adjust) the endpoint, see what
the provider can do (tools, structured output, streaming, remote, needs a key, needs consent) and set
limits (maximum output tokens per request, request timeout, maximum requests per session). Choices
survive a restart.

**Why this priority**: Every provider-backed feature needs a single, explicit, persisted selection;
without it the studio can only use the MG-117 loopback field.

**Independent Test**: With a temporary settings file, select each provider, set model, endpoint and
limits, reopen the panel and check the restored values and the capability summary; check the default
state on a fresh settings file.

**Acceptance Scenarios**:

1. **Given** a fresh settings file, **When** the Models panel opens, **Then** the provider is Offline, the model id is empty, no request is possible and nothing is contacted.
2. **Given** the user selects Claude and types a model id, **When** the panel is reopened, **Then** provider, model id, endpoint and limits are restored exactly.
3. **Given** Claude is selected, **When** the capability summary is shown, **Then** it lists remote, tool use, structured output, credential required and consent required.
4. **Given** limits outside their allowed ranges, **When** they are applied, **Then** they are rejected with a reason and the previous valid values stay in force.

---

### User Story 2 - Enter my API key safely (Priority: P1)

A user pastes their Claude API key into a password-style field and saves it. The key goes only to the
Windows Credential Manager entry used by MG-169; the panel shows only whether a key is stored, never the
key. The user can remove the key.

**Why this priority**: Claude cannot be used without a key, and keys must never land in settings,
projects or logs.

**Independent Test**: Use an in-memory credential store and a unique Windows Credential Manager test
target; save a fake key, check the store holds it, the settings file and status texts do not contain it,
and remove it.

**Acceptance Scenarios**:

1. **Given** a well-formed fake key, **When** saved, **Then** the credential store holds it, the input field is cleared, the status says "stored" and the settings file does not contain the key text.
2. **Given** a malformed key (too short, spaces, control characters), **When** saved, **Then** it is rejected with the MG-169 reason and nothing is stored.
3. **Given** a stored key, **When** the user removes it, **Then** the store no longer has it and the status says "no key".

---

### User Story 3 - Approve a studio computer on my private network (Priority: P2)

A user who runs a local model server on another computer in the studio approves that exact private IP
and port (MG-170 local profile) from the Models panel and can remove the approval later.

**Why this priority**: MG-170 implemented the policy but offered no UI; the approval must be explicit.

**Independent Test**: Add and remove local profiles in the panel and check persisted network settings
and the endpoint policy decisions.

**Acceptance Scenarios**:

1. **Given** `192.168.1.20:1234`, **When** added, **Then** it is persisted as a local profile and an endpoint on that host and port is admitted in local-only mode.
2. **Given** a public IP, a host name, a loopback address or an invalid port, **When** added, **Then** it is rejected and nothing is persisted.

---

### User Story 4 - Consent before the studio contacts a remote provider (Priority: P1)

When the user starts a provider-backed action (plan with a model) and the selected provider requires
consent, the MG-171 consent dialog appears first; nothing is sent unless the user allows it. A prior
grant for the same destination and model is reused.

**Why this priority**: MG-171 built the dialog; the studio must actually use it.

**Independent Test**: Replace the dialog with a scripted prompter in the studio; with "deny" no job is
started and a 127.0.0.1 mock server sees zero connections; with "allow" the request proceeds.

**Acceptance Scenarios**:

1. **Given** Claude selected with a configured model and the prompter answering "do not allow", **When** the user plans with the model, **Then** no job starts and zero connections are made.
2. **Given** the prompter answering "allow for this session", **When** the user plans, **Then** the request is sent and a second plan in the same session does not prompt again.
3. **Given** a loopback local provider, **When** the user plans, **Then** no consent prompt is shown (loopback needs none, per MG-171).

---

### User Story 5 - Workspace selection for unscoped keys (Priority: P3)

A user whose API key is not scoped to a workspace enters a workspace id; the Claude adapter then sends it
in the `anthropic-workspace-id` header. Without a configured id, the header is not sent.

**Why this priority**: Required by the official API only for unscoped keys; optional for others.

**Independent Test**: Validate ids; against a 127.0.0.1 mock check the header is present only when
configured.

**Acceptance Scenarios**:

1. **Given** `wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ`, **When** saved and a request sent, **Then** the mock receives exactly that header value.
2. **Given** no workspace id, **When** a request is sent, **Then** no workspace header is sent.
3. **Given** `workspace-1`, a value with spaces, or an over-long value, **When** saved, **Then** it is rejected and not persisted.

---

### User Story 6 - Upgrade without leaking secrets (Priority: P1)

Settings written before this feature (unversioned keys) or containing a secret by mistake are migrated:
known fields move to the new versioned layout, any API-key-like value is moved into the credential store
(when valid) and always erased from the settings file, and a settings file from a newer, unknown version
is left untouched while the studio stays offline.

**Why this priority**: Acceptance requires secure profile migration.

**Independent Test**: Write legacy settings files by hand (including a fake key), run the migration,
check the resulting layout, the credential store and that the file no longer contains the key bytes.

**Acceptance Scenarios**:

1. **Given** legacy `llm/endpoint` and `llm/model` values, **When** migrated, **Then** they become the local-compatible provider's endpoint and model and the version marker is written.
2. **Given** a legacy key-like value under any provider/LLM key, **When** migrated, **Then** it is moved to the credential store, removed from the settings file, and the migration report says so without the key text.
3. **Given** a settings file marked with a future version, **When** loaded, **Then** nothing is rewritten, the provider is Offline and the report names the unsupported version.
4. **Given** migration runs twice, **Then** the second run changes nothing.

### Edge Cases

- Model id with spaces, control characters, URL syntax or over 128 characters: rejected.
- Claude endpoint other than the official HTTPS origin: accepted only if the networking policy accepts it; the policy still decides at send time.
- Local-compatible endpoint not loopback and not an approved local profile/allowlisted HTTPS host: saved but the request is refused by the policy without any connection.
- Provider set to Claude but no key, no model, network mode offline or host not allowlisted: the action is refused with the specific reason; no connection.
- Workspace id never appears in logs together with a key; it is not a secret but is still validated.
- The credential store is unavailable (write fails): error shown, nothing written elsewhere.
- Settings file unreadable or values of the wrong type: defaults (Offline) are used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Models panel MUST let the user select the provider (Offline, local compatible, Claude); the default for missing, invalid or unreadable settings MUST be Offline.
- **FR-002**: The model identifier MUST be user-entered; MidiGenesis MUST NOT ship a built-in default model id or any hardcoded Claude model version in product source; an empty model id MUST block provider requests.
- **FR-003**: Model ids MUST be validated (1..128 characters, letters, digits and `._:/@-`, starting with a letter or digit).
- **FR-004**: The endpoint MUST be shown and editable per provider (Claude default: the official API origin); every request still goes through the MG-139/MG-170 networking policy.
- **FR-005**: Limits MUST be configurable and bounded: max output tokens per request 1..64000, timeout 1..600 s, max requests per session 0..10000 (0 = no limit); out-of-range values are rejected.
- **FR-006**: The panel MUST show the selected provider's capabilities as declared by the provider contract.
- **FR-007**: An API key field (masked) MUST save only through the MG-169 credential store after MG-169 validation, clear itself after saving, and show only stored/not stored; keys MUST NOT be written to settings, projects, logs or status texts.
- **FR-008**: The panel MUST allow adding and removing MG-170 local profiles (private IP literal + port + label); invalid entries are rejected and nothing is persisted.
- **FR-009**: Provider-backed studio actions MUST ask for consent through the MG-171 dialog (replaceable prompter for tests) when the provider requires consent and no grant exists, and MUST NOT start any job or connection unless the answer is Allow; the consented limits are the configured limits.
- **FR-010**: An optional workspace id MUST be validated as `wrkspc_` followed by 1..64 letters or digits; when set, the Claude adapter MUST send it as `anthropic-workspace-id`; when empty, no header is sent. Invalid values are never persisted or sent.
- **FR-011**: Settings MUST carry a version marker; migration MUST map known legacy keys, move key-like values (key name containing key/token/secret/password, or a value recognised as key-like) to the credential store (when valid and no key is stored yet) and always erase them from settings, leave unknown future versions untouched (Offline), and be idempotent; a migration report MUST list actions without secret text.
- **FR-012**: The provider configuration MUST be convertible into the existing Claude and local-compatible adapter configurations (provider, model, endpoint, limits, network settings, credential source, consent check), without opening any connection.

- **FR-013** (amendment 2026-11-30): The panel MUST offer the key-file controls listed in the amendment clarification, each with an accessible name; keys are shown only masked and the key field clears after saving.
- **FR-014**: Settings MUST persist the key-file path (empty = not used) and the explicitly selected account (an e-mail or `credential-manager`) and never a key; a key-like value is never accepted as either.
- **FR-015**: Studio Claude requests MUST use the account-aware credential source (explicit selection > first key-file account > Credential Manager key) and the MG-169 failover policy; notices appear in the panel and status bar and are never stored in the composition; an automatic failover is not persisted as a selection.

### Key Entities

- **Provider settings**: provider kind, per-provider model id and endpoint, limits, optional workspace id, settings version.
- **Migration report**: actions performed (mapped keys, secrets moved/erased, unsupported version), never secret values.
- **Local profile**: private IP literal, port, label (MG-170).
- **Consent prompter**: function asking the user (dialog in the studio, scripted in tests) and returning the chosen consent scope.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a fresh settings file the provider is Offline and 0 connections are made by any provider-backed action.
- **SC-002**: 0 product source files contain a hardcoded Claude model id (checked by a test scanning product sources).
- **SC-003**: 100% of migration fixtures (legacy keys, embedded fake key, future version, repeated run) produce the expected layout; the fake key bytes appear 0 times in any migrated settings file.
- **SC-004**: With consent denied, 0 connections reach the mock server; with consent allowed, exactly the expected requests are sent.
- **SC-005**: The workspace header is present in 100% of requests when configured and in 0% when not.
- **SC-006**: Every new button in the Models panel has an accessible name.
- **SC-007**: No real network call and no real key are used in any test.

- **SC-008** (amendment): Offscreen tests prove startup selection of the first account, persisted e-mail-only switching, saving through both add/edit options, failover on 401 against a loopback mock, and no switch on 429.

## Assumptions

- Autonomous run: defaults below are documented reversible decisions, not owner approvals. Enabling a provider, supplying a real key and any spending remain owner decisions; real-provider validation is MG-181.
- Before MG-172 the studio persisted no provider profile (the MG-117 loopback endpoint and model fields were session-only); legacy keys `llm/endpoint`, `llm/model`, `llm/apiKey`, `claude/apiKey`, `claude/model` are treated as the pre-versioned layout so hand-edited or experimental settings migrate safely.
- Limits configured here are enforced through the MG-171 consented limits and the adapters' own bounds; cost/rate budgets are MG-176.
- Non-goals: structured output (MG-173), tool loop (MG-174), streaming (MG-175), budgets (MG-176), retries (MG-177), real provider calls (MG-181), MCP.
- Workspace id format from the official API overview (fetched 2026-11-30): example `wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ`; responses carry a `wrkspc_`-prefixed id.
