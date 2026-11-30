# Feature Specification: MG-292 Provider studio UX

**Feature Branch**: `worktree-agent-ad4cc50045413fdd8` (spec directory `292-mg-292-provider-studio-ux`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-292 Provider studio UX: Integrate Claude/local/offline selection, consent, credential management, model status, cost and transcript settings in the Qt studio. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt offline/mock/provider workflows with no background network. Reuse existing code: Claude adapter, key-file loader (masked keys, failover only on 401/403, manual Switch account on 429/spend/529), consent MG-171, budget MG-176, privacy filter MG-179, audit MG-180, local LM Studio provider, ModelManager. New GUI in src/gui/provider_studio.*; mainwindow touched minimally. Prove with offscreen Qt tests: no network at startup or idle, offline default, every provider action requires consent."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: How is "no background network" proven, given network code lives in one guarded transport? → A: Process-wide transport counters (transport attempts, host lookups, network objects created) are incremented in the single guarded transport and the system host resolver; tests read them before and after startup, idle and settings edits and require no change. A widget-tree check also requires zero network-manager children.
- Q: Does a local (loopback LM Studio) action also need consent in the studio? → A: Yes. In the studio every Local or Claude action asks for consent for the exact destination and model (session or persistent), even where the adapter would not require it. Mock and Offline need none (nothing leaves the process).
- Q: What does "Check status" send for Claude? → A: One minimal request (8 output tokens, fixed connectivity prompt, no score data) through privacy filter → budget → account failover → Claude adapter with the consent check; for Local it uses the existing connectivity check through the same consent gate. Status is never refreshed automatically.
- Q: Where are the studio cost/transcript preferences stored? → A: In the per-user settings file under group `studio/` with a version marker: prices (input/output per MTok, blank = unknown, currency label), budget limits (max requests, max total tokens, max cost), transcript retention days (0..365, default 0), share title / share track names (default off), mock mode flag. No secrets ever; invalid values load as defaults.
- Q: Which consent prompt does the studio use? → A: The existing MG-171 consent dialog by default, injectable for tests (same pattern as MainWindow::setConsentPrompter); declining or closing grants nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline by default, never contacting anything on its own (Priority: P1)

A musician opens the studio for the first time. The provider studio shows that the studio works offline,
that no model provider is selected and that nothing will be contacted. Leaving the studio open and idle, or
browsing every provider section, never contacts a network host or resolves a host name.

**Why this priority**: The offline default and zero background traffic are constitutional; every other story
depends on them.

**Independent Test**: Start the studio with a fresh settings file, open the provider studio, wait idle, switch
between sections and modes without pressing an action button, and observe zero transport attempts, zero host
lookups and zero network objects.

**Acceptance Scenarios**:

1. **Given** a fresh settings file, **When** the studio starts, **Then** the provider studio shows mode "Offline", status "nothing is contacted", and the transport counters stay at zero.
2. **Given** a configured Claude provider with a key and a persistent consent grant, **When** the studio starts and stays idle for at least one second, **Then** no request, host lookup or network object is made (status is "not checked").
3. **Given** any mode, **When** the user edits settings (mode, model, prices, limits, transcript retention), **Then** nothing is contacted.

---

### User Story 2 - Every provider action asks for consent first (Priority: P1)

The musician selects Claude or a local (LM Studio compatible) server and presses "Check status". Before
anything is sent, the studio shows what would leave the computer (destination, model, data categories,
retention note and cost note) and asks for consent for this session or persistently. Declining sends nothing.
A grant can be revoked from the studio at any time and the next action asks again.

**Why this priority**: Consent before every provider contact is a hard rule (MG-171) and must be visible in
the integrated UX.

**Independent Test**: With a mock consent prompter that declines, every provider action leaves the transport
counters unchanged; with one that allows, exactly the expected requests reach a loopback mock server.

**Acceptance Scenarios**:

1. **Given** Claude or local mode and no grant, **When** the user presses "Check status", **Then** the consent prompt is shown before any request; declining leaves zero requests and the status says "consent declined".
2. **Given** a session grant, **When** the user presses "Revoke consent", **Then** the next provider action asks again.
3. **Given** a gate failure (no model id, network mode offline, endpoint refused, no usable key), **When** the user presses an action, **Then** no prompt and no request occur and the reason is shown.

---

### User Story 3 - Credentials and accounts without ever showing a key (Priority: P2)

The musician sees which credential source is active (key-file account, Credential Manager or none), the
active account with its masked key ("sk-ant-…WXYZ"), and can switch account manually. Usage limits (429,
spend limit, 529) are shown as notices with a manual "Switch account" path; the studio never switches on such
a limit by itself. Only an unusable key (401/403) fails over automatically, with a notice.

**Why this priority**: Credential handling already exists (MG-169/MG-172 amendment); the studio must expose
it coherently and safely.

**Independent Test**: Load a fixture key file with fake keys, verify the account list shows e-mails and
masked keys only, no widget text contains a key, and switching selects the chosen account.

**Acceptance Scenarios**:

1. **Given** a key file with two fake accounts, **When** it is loaded, **Then** the studio lists both accounts with masked keys and the active account is the first one.
2. **Given** an account list, **When** the user chooses another account and presses "Switch account", **Then** it becomes active and is persisted by e-mail only.
3. **Given** any state, **Then** no widget text, setting value or transcript contains key text.

---

### User Story 4 - Cost limits and transcript settings in one place (Priority: P2)

The musician enters prices per million tokens for the selected model (blank means unknown), sets session
limits (requests, tokens, cost), and sees a worst-case cost per request (or "unknown"). They decide whether
redacted transcripts are kept (off by default, 1-365 days), whether the title and track names may be shared,
and can delete all stored transcripts.

**Why this priority**: Cost and transcript controls exist as engines (MG-176, MG-179) but have no studio UI.

**Independent Test**: Set prices and limits, verify persistence and the displayed estimate; enable retention,
run a mock-backed action, verify one redacted transcript entry; delete all.

**Acceptance Scenarios**:

1. **Given** no prices, **Then** the estimate reads "unknown", never zero.
2. **Given** an output price of 15 per MTok and 1000 max output tokens, **Then** the worst-case output cost shown is 0.015000 in the price currency.
3. **Given** retention 0 (default), **When** a provider action succeeds, **Then** nothing is written; with retention 7 one redacted entry is written.
4. **Given** stored settings, **When** the studio restarts, **Then** prices, limits, retention and sharing choices are restored and no secret appears in the settings file.

---

### User Story 5 - Mock mode for trying the workflow without any provider (Priority: P3)

The musician picks "Mock (offline demo)" to try the provider workflow. Actions run against an in-process
scripted provider, clearly labelled "mock — not a real model", with no consent prompt (nothing leaves the
process) and no network object.

**Why this priority**: Useful for demos and tests; lower value than real provider control.

**Independent Test**: In mock mode press "Check status"; the result is labelled mock and the counters stay zero.

**Acceptance Scenarios**:

1. **Given** mock mode, **When** the user presses "Check status", **Then** the status reports the mock provider and says it is not a real model, and zero transport attempts occur.

### Edge Cases

- Stored mode refers to a future or unknown provider kind: load as Offline.
- Invalid price text (negative, non-numeric): rejected, previous value kept, message shown.
- Revocation while a check is running: the request is cancelled by the existing consent machinery; status says revoked.
- Key file missing or malformed: issues shown by line number only; no key text.
- All key-file accounts rejected (401/403): status says exhausted; nothing is sent; manual switch or reload needed.
- Usage limit (429/spend/529) during a check: notice names account and retry time; no automatic switch.
- Transcript directory not writable: action result still shown; transcript error reported, not fatal.
- Over-cap request (budget): refused unless the user approves (fail closed without an approver).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST provide a provider studio panel with modes Offline (default), Mock (offline demo), Local server, and Claude.
- **FR-002**: The studio MUST make no network request, host lookup or network object creation at startup, while idle, or in response to settings edits; contact happens only from an explicit user action.
- **FR-003**: Every provider action (Local or Claude) MUST obtain consent for the exact destination and model before any request; declining MUST result in zero requests.
- **FR-004**: The panel MUST show consent state (none / session / persistent) and allow revoking the grant for the current provider and revoking all grants.
- **FR-005**: The panel MUST show the credential source, the active account e-mail and masked key, the account list (e-mails and masked keys only), and offer manual "Switch account" and key-file loading; it MUST never display, persist or log key text.
- **FR-006**: The panel MUST never switch accounts automatically on usage limits (429, spend limit, 529); it shows the notice instead. Automatic failover only for 401/403 (existing behaviour).
- **FR-007**: The panel MUST show model status: mode, model id, capabilities, gate reason, and the last explicit check result with time; status is "not checked" until the user checks.
- **FR-008**: The panel MUST let the user enter per-model prices (blank = unknown) and session budget limits, persist them, and display a worst-case cost per request or "unknown".
- **FR-009**: Provider actions MUST run through the privacy filter and the budget decorator with the configured limits; over-cap attempts fail closed unless approved.
- **FR-010**: The panel MUST let the user set transcript retention (0 = off default, 1-365 days) and sharing of title/track names, persist them, write only redacted transcript entries when enabled, and delete all transcripts.
- **FR-011**: Mock mode MUST use an in-process scripted provider labelled as a mock and never be presented as a real model.
- **FR-012**: Settings MUST be stored without secrets; invalid stored values load as defaults.
- **FR-013**: All controls MUST have accessible names.

### Key Entities

- **Studio mode**: Offline, Mock, Local, Claude; derived from the persisted provider choice plus a studio flag for Mock.
- **Studio provider preferences**: prices (input/output per MTok, currency), budget limits, transcript retention, sharing flags; no secrets.
- **Status record**: last action, time, outcome text, whether it was a mock.
- **Transport counters**: process-wide counts of transport attempts, host lookups and network objects, used as the test oracle.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Startup plus at least 1 second idle produces 0 transport attempts, 0 host lookups and 0 network objects in each of the four modes.
- **SC-002**: 100% of provider actions with consent declined produce 0 requests; with consent allowed, exactly one check request reaches the loopback mock.
- **SC-003**: 0 occurrences of fake key text in any widget text, settings file or transcript after a full workflow.
- **SC-004**: A fresh profile shows Offline mode in 100% of starts.
- **SC-005**: Prices, limits, retention and sharing choices survive a restart in 100% of test runs.

## Assumptions

- Reuses ModelManager (provider settings, network policy, key file, accounts), ConsentStore/ConsentDialog, BudgetedProvider, PrivacyFilteredProvider, TranscriptStore and the Claude/compatible adapters; no new provider code.
- Mock mode is a studio-level choice; the persisted provider choice stays Offline in mock mode so other studio features see no provider.
- Local servers are treated like remote ones for consent in the studio (every provider action asks), stricter than the adapter minimum.
- No new external source: S072 (data retention) and S074 (pricing) already inform MG-292.
- Audit records (MG-180) keep their existing behaviour; the studio links to them only through the existing transcript/privacy settings.
- Non-goals: no automatic status polling, no model download, no price constants, no account creation, no new network code.
