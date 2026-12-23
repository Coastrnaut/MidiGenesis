# Feature Specification: Offline switch stops sending (MG-4071)

**Feature Branch**: `fix/mg-4071-offline-switch`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Re-check of MG-170, report C:/GIT/MidiGenesis-tmp/rechecks/MG-170.md finding G1: after the person chooses Offline, the
studio can still send, and be billed, with the network settings of the last request.

## Background

The studio keeps the provider it built for the AI song flow, the contextual actions and the verb route, so that one budget
ledger serves the session. It reuses the kept provider when its route key is equal. The key holds the provider kind, model,
endpoint, entry point, output limit and the spend-safety settings, but not the stored network settings (mode, approved hosts,
approved LAN servers). Each adapter keeps its own copy of the network settings, taken when the provider was built, and judges
every request against that copy. The Models panel's network controls (network mode, remove host, remove LAN server) save the
settings but never tell the connection, so the kept provider is never dropped.

The fault came in with 47fcc709f1 (2026-12-02, round 4: "wire the AI connection for real") and is in every studio built from
main since then.

## Clarifications

### Session 2026-12-22

- Q: Does every configuration change (connect dialog, local offer, AI settings page) also cancel a running request, or only a network change? → A: Only a change of the stored network settings cancels; the other changes keep today's behaviour (drop the kept chains, the running request finishes) (FR-003, FR-004).
- Q: How does the connection know the network settings changed? → A: It compares the route key part built from the stored settings with the one it last saw; a Models panel change notifies it, and every route reads the stored settings again, so a writer outside the panel is covered by the key (FR-001, FR-002).
- Q: Which running requests are cancelled? → A: Requests of the providers the studio connection keeps (compose chain, verb chain, API verb route session); a composer session run already going and an open Proof E run are named for registration, not cancelled here (FR-003, FR-006).
- Q: (added 2026-12-22 ~19:55 EST, lead: a cold build of the old commit takes a build place others need) What is "the code
  before the fix" for SC-006? → A: The fix's product lines reverted in place on the current branch by a planted patch
  (MG_PLANT_4071_BEFORE_FIX: the network settings left out of the route key, networkSettingsChanged doing nothing, the API
  verb route session not compared with the stored network settings), with the tests unchanged; built, run red with its
  log kept, then reverted. A cold build of 36f24c043f^ was not made.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choosing Offline stops the next request (Priority: P1)

A person has planned a song with a connected model, then sets Models > Network mode to "Offline (no network)" and asks for a
new plan. Nothing leaves the computer and the refusal says why.

**Why this priority**: the person's explicit "no network" choice is ignored today, and a cloud request costs money.

**Independent Test**: an offscreen studio window with a planted loopback model server: plan once, choose Offline in the Models
panel, plan again; count the server's connections.

**Acceptance Scenarios**:

1. **Given** a plan was received through the loopback server, **When** the person chooses Offline in the Models panel and asks
   for a new plan, **Then** the server sees no new connection and the flow shows the refusal `net.offline`.
2. **Given** the same window, **When** the network settings are changed to Offline without the Models panel (another window
   or any other writer of the settings file), **Then** the next plan request also makes no connection and shows `net.offline`.
3. **Given** nothing changed, **When** the person asks for another plan, **Then** the kept provider is reused (no new provider
   is built), so the budget ledger of the session is unchanged in behaviour.

---

### User Story 2 - A request that is running is cancelled (Priority: P1)

A plan request is waiting for its answer when the person chooses Offline. The request is cancelled at once instead of running
to its timeout; what already arrived is kept, and nothing is sent again by itself.

**Why this priority**: the person turned networking off; a long request should not keep the connection open for minutes.

**Independent Test**: the planted server receives the request and never answers; choosing Offline ends the flow's wait within
seconds and the server sees no further request.

**Acceptance Scenarios**:

1. **Given** a plan request was received by the server and is unanswered, **When** the person chooses Offline, **Then** the flow
   is no longer busy within 10 seconds, the server's request count is unchanged, and no generation starts.

---

### User Story 3 - Removing an approved host or LAN server drops the kept provider (Priority: P2)

The person removes an approved host ("Remove selected host") or an approved LAN server ("Remove server"). The provider kept
with the old approvals is never used again; the next request is judged against the current approvals.

**Independent Test**: approve a host and a LAN server, get a provider, remove each in turn and check that a new provider is
built each time; the removed LAN server is refused by the current settings. Nothing contacts the LAN server or the host.

**Acceptance Scenarios**:

1. **Given** a kept provider built with a LAN server approved, **When** the LAN server is removed, **Then** the next route builds a
   new provider.
2. **Given** a kept provider built with a host approved, **When** the host is removed, **Then** the next route builds a new provider.

### Edge Cases

- A change that leaves the network settings equal (the Models panel reloading what is stored) drops nothing and cancels nothing.
- The settings change while no provider is kept: nothing to drop; the next route builds with the current settings.
- The Claude API verb route session (MG-3655) is kept apart from the compose chain: it is dropped by the same change, and a kept
  route session built with other network settings is not handed out.
- Choosing provider Offline, or revoking consent, already stops sending (route checks them); unchanged.
- A cancelled request's recorded outcome stays unknown until it answers (MG-585): it is never resent.
- A refusal after Offline is shown as a refusal: nothing switches to another provider, and the offline planner is not used
  by itself (no silent fallback or switch).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The route key of every kept provider of the studio connection MUST include the stored network settings: the
  mode, every approved host with its port and every approved LAN server with its port. A provider built with other network
  settings MUST NOT be reused.
- **FR-002**: A change of the stored network settings made in the window's Models panel (network mode, add or remove host,
  add or remove LAN server) MUST reach the studio connection, which drops its kept providers (compose chain, verb chain and the
  Claude API verb route session).
- **FR-003**: On such a change the studio connection MUST cancel a request of a kept provider that is still running; what
  already arrived is kept, and nothing is resent automatically.
- **FR-004**: A reload that leaves the network settings equal MUST NOT drop or cancel anything.
- **FR-005**: The kept Claude API verb route session MUST NOT be handed out when it was built with other network settings than
  the stored ones; the next click builds a new one.
- **FR-006**: The places that keep a provider, or a copy of the network, consent or limit settings, MUST be listed with file
  and line and whether a change reaches them (section Inventory below); places with the same fault that this feature does not fix
  are named for registration.
- **FR-007**: The checks MUST use only planted loopback servers, an in-memory key store holding no key (no key is read, copied or
  logged), and no outbound connection; the approved LAN server and host are never contacted.

### Inventory of kept providers and settings copies (FR-006)

Lines are on main at e3f74f7f30.

| Place | Kept | Holds | Does a change reach it | Same fault |
|---|---|---|---|---|
| StudioAiConnection `chain_`, `verbChain_` (src/gui/ai_connection.h:159, 163; set src/gui/ai_connection.cpp:308, 313) | provider chain | copy of network settings, credential source, consent check, budget, prices | key of kind, model, endpoint, entry, output limit, spend safety (ai_connection.cpp:260-265); `configurationChanged()` (:511) from the local offer (:227), connect dialog (:241), AI settings page (:796). Not the network settings | Yes: fixed here (FR-001..003) |
| StudioAiConnection `verbApiRoute_` (ai_connection.h:166; built ai_connection.cpp:813-836, early return :815) | ApiVerbRoute over the verb chain, cap and prices (include/midigenesis/ai/api_verb_route.h:116) | the verb chain, a copy of cap and prices | only `configurationChanged()` (:519) | Yes: fixed here (FR-002, FR-005). A changed cost cap or price also does not rebuild it (spend-safety key reaches the verb chain only): named, not fixed |
| AiSongFlow `inFlight_` (src/gui/ai_song_flow.h:167) | the provider of one ask | the kept `chain_` | taken per ask (src/gui/ai_song_flow.cpp:188, 199), released :219, 229; the repair request reuses it (:223-225) | Yes through `chain_`: fixed by FR-001..003 |
| AiVerbPanel `transport_` (src/gui/ai_verb_panel.h:97) | verb transport | the "api" route, i.e. `verbApiRoute_` | looked up per Prepare (src/gui/ai_verb_panel.cpp:363-365) unless pinned by `setTransport` (:249) | Yes through `verbApiRoute_`: fixed by FR-005 |
| ModelProviderVerbTransport `provider_` (src/gui/ai_verb_transport.h:95) | the provider it was given | whatever it was given | never rebuilt | inherits its provider's state |
| Proof E panel `transport_`, `runTransport_` (src/gui/brief_editor.h:136, 142) | verb transport | the "api" route | looked up per call (src/gui/brief_editor.cpp:424); `runTransport_` kept while a run is open (:480-487) | Through `verbApiRoute_`: new runs fixed; a run already open keeps its transport until it ends: named |
| ComposerSession `provider_`, `gated_`, `innerProvider_`, `overrideProvider_`, `runGate_` (src/gui/composer_session.h:213-223) | chain per run | copy of network from `ModelManager::claudeConfig`/`approvedLlm` (src/gui/mainwindow.cpp:518-562), consent epoch, spend safety | rebuilt at every run start (src/gui/composer_session.cpp:291-322, called :401), reading the Models panel's settings live and gated by `providerGateReason` (src/gui/panels.cpp:1158) | Partly: a run already going keeps its chain for all its role and tool turns, and a network change does not cancel it: named for registration |
| Role tools (`buildToolPolicy`, src/gui/composer_session.cpp:331) | registry tools only | the session's provider | as ComposerSession | as ComposerSession |
| Claude Code route `current_` (include/midigenesis/qt/cli_studio_route.h:194) | chain per send | consent checked per call (src/qt/cli_studio_route.cpp:503) | built per send (:507-522), reset :532 | Not kept. But no network mode is read in src/qt/cli_studio_route.cpp, src/qt/claude_cli.cpp or src/qt/claude_cli_provider.cpp: network Offline does not stop the Claude Code route. Named for registration |
| Provider Studio `factory_`, `batch_` (src/gui/provider_studio.h:135, 147) | check chain per call | network read live from the Models panel | built per call (src/gui/provider_studio.cpp:1016); the batch gets the config per action (:572, 609, 628, 663) | No |
| MCP server (src/mcp/studio_roles.cpp:156-164) | none: `--provider` resolved per call, mock or replay only | none | n/a | No |
| Adapters' copies (`cfg_.network` judged at src/qt/claude.cpp:262, src/qt/claude_batch.cpp:98, src/qt/llm.cpp:578; filled at ai_connection.cpp:269, 277, 283, panels.cpp:913, 1181) | by-value config | network settings | only by building a new adapter | the reason the key must hold the settings |

### Key Entities

- **Route key**: what the studio connection compares to decide that a kept provider may serve the next request.
- **Stored network settings**: mode (offline, local only, approved remote), approved hosts with ports, approved LAN servers with
  ports, as saved in the window's settings file.

## Success Criteria *(mandatory)*

- **SC-001**: After Offline is chosen in the Models panel, 0 new connections reach the model server and the refusal names
  `net.offline` (1 of 1 checks).
- **SC-002**: After Offline is written to the settings without the Models panel, 0 new connections and `net.offline`.
- **SC-003**: A request waiting when Offline is chosen ends within 10 seconds, with 0 further requests.
- **SC-004**: Removing the LAN server and removing the host each lead to a new provider on the next route (2 of 2).
- **SC-005**: The route-key check catches both planted faults (network settings left out of the key; only the mode in the key).
- **SC-006**: The new check fails on the code before the fix (the fix reverted by a planted patch, see Clarifications;
  failing log kept) and passes after it.

## Assumptions

- Cancelling uses the existing provider cancel (the flow keeps the outcome unknown; MG-585 no-resend unchanged).
- The settings file is cheap to read for each route; the key reads the stored settings, not the Models panel's copy, so a
  writer outside the panel is covered.
- The Claude Code route, the running composer session run, the open Proof E run and the verb route's cap and price copies are
  named for registration (FR-006) and not changed here; `contextReply` (MG-4048, same file) is not touched.
- GUI parts are tested offscreen; slot 8's GUI ownership does not cover src/gui/ai_connection.cpp's route key (the lead assigned
  this fix to this branch).
