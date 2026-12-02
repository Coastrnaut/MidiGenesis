# Feature Specification: MG-589 Local model auto-detect

**Feature Branch**: `589-mg-589-local-model-auto-detect`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-589 Local model auto-detect: Detect a running LM Studio (loopback) with its loaded model and context length and offer it on the start screen. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Loopback only; nothing leaves the PC; embedding models excluded; works with the 65k-context Qwen setup. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: Round 4 plan `docs/round4/round4-plan.md` (owner-started 2026-12-01). Depends on MG-588
(shared parameter derivation) and on the MG-585 online-offer policy, both built in parallel by other agents. This
feature therefore defines two seams: an *acceptance gate* (supplied by MG-585) and a *parameter deriver* (supplied by
MG-588), with an interim deriver used until MG-588 lands. The Spec Kit binder (`scripts/speckit_feature.py`) has no
Round 4 ledger records yet, so this directory was created by the speckit-specify workflow
(`create_new_feature.py --number 589`) instead of the binder. Owner decision 2026-12-01: "Yes, auto-detect".

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: Which triggers may start a probe, given the MG-585 policy object is built in parallel? → A: Only "AI accepted" (with the injected acceptance gate returning true) and "AI settings opened" (an explicit settings visit is itself the person's request). The acceptance gate is a `std::function<bool()>` seam; when it is unset, "AI accepted" counts as not accepted (fail closed).
- Q: Which endpoint order, and what if both native endpoints are absent? → A: Per port: the documented native list `GET /api/v1/models` first, the older beta list `GET /api/v0/models` second (only on 404/405 or an unexpected shape), the OpenAI-compatible `GET /v1/models` third (context unknown). A connection failure on a port skips the remaining endpoints of that port.
- Q: What timeout is "short"? → A: 1500 ms per request (FR-003 bound 2 s); at most 2 ports x 3 endpoints, so a full run is bounded by 9 s and is usually one request per port.
- Q: Which model is offered when several chat models are loaded? → A: The first loaded chat model in server order is the primary offer; the others are listed. On the OpenAI-compatible fallback (no loaded state) an offer is made only when exactly one chat model is listed, with context unknown.
- Q: What does the interim parameter derivation produce until MG-588 lands? → A: context = loaded context; output limit = a quarter of the context clamped to 1024..16384 (2048 when the context is unknown); timeout 300 s (the MG-178 LM Studio preset); tools = the server's tool-use flag when reported, otherwise on; structured output on. For 66048 tokens: output 16384. The values are labelled "interim" so MG-588's deriver replaces them through the seam.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A running LM Studio model is offered with its real context length (Priority: P1)

A musician who runs LM Studio on the same computer with a chat model loaded accepts AI on the start screen (or opens
the AI settings). MidiGenesis looks for the server on this computer only, finds the loaded model and its loaded
context length, and offers "Use local model <name>" with the parameters already filled in. One confirm selects it.

**Why this priority**: This is the whole value of the feature: the owner's setup (qwen/qwen3.8-27b loaded with a
66048-token context) becomes usable without typing a model id or a context length.

**Independent Test**: A scripted loopback server (labelled mock) answers as LM Studio with one loaded chat model of
66048 tokens and one embedding model; detection returns exactly one offer for the chat model with context 66048 and
derived limits that pass the existing local settings validation.

**Acceptance Scenarios**:

1. **Given** AI was accepted and a loopback server reports `qwen/qwen3.8-27b` loaded with context 66048, **When**
   detection runs, **Then** one offer "Use local model qwen/qwen3.8-27b" appears with context 66048 and an output
   limit below it.
2. **Given** the offer is shown, **When** the musician confirms it, **Then** the provider settings select the local
   compatible provider with that model, endpoint and parameters, and nothing is sent to the model.
3. **Given** the server also lists an embedding model, **When** detection runs, **Then** the embedding model is never
   offered.

---

### User Story 2 - Nothing is probed before the musician accepts AI (Priority: P1)

At a plain launch (before the person accepted AI and before the AI settings were opened) MidiGenesis makes no
connection at all, not even to this computer.

**Why this priority**: Owner amendment 2026-12-01: zero outbound connections until the person accepts.

**Independent Test**: With the acceptance gate reporting "not accepted" and the trigger "plain launch", detection
returns a typed "not allowed" result and the scripted server records zero connections.

**Acceptance Scenarios**:

1. **Given** a plain launch, **When** detection is requested, **Then** it is refused with `detect.not_allowed` and no
   connection is made.
2. **Given** the AI settings page is opened, **When** detection runs, **Then** it probes the loopback ports.

---

### User Story 3 - Clear states when no usable model is found (Priority: P2)

When no server answers, no chat model is loaded, the server requires a token, or the configured port differs, the
musician sees a short typed reason and can continue offline or open the AI settings; nothing is retried in the
background.

**Independent Test**: Scripted servers for each case produce the expected typed state.

**Acceptance Scenarios**:

1. **Given** nothing listens on the probed ports, **Then** the state is "no local server found" within the short
   timeout.
2. **Given** a server with only embedding models or no loaded model, **Then** the state is "no chat model loaded".
3. **Given** a server answering 401, **Then** the state is "token required" (the token itself is never shown).
4. **Given** the configured endpoint uses another loopback port, **Then** that port is probed as well (1234 first).

### Edge Cases

- A configured endpoint that is not loopback is never probed by detection (detection is loopback only).
- A configured loopback endpoint on port 1234 (or an endpoint without a port) adds no second probe: each port is
  probed at most once per run.
- Several chat models loaded: each is listed; the first loaded one is the primary offer.
- A server that only implements the OpenAI-compatible model list (no native API): models are listed with "context
  unknown"; a single offer is made only when exactly one chat model is listed.
- Malformed or oversized answers produce "not an LM Studio compatible server" and are not retried.
- Loopback consent policy "require" (MG-486): detection asks for consent first like any other loopback request.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Detection MUST connect only to the loopback literal `127.0.0.1`, on port 1234 and on the port of the
  configured local endpoint when that endpoint is loopback; no other host, no name lookup.
- **FR-002**: Detection MUST run only when the trigger is "AI accepted" with the acceptance gate reporting accepted,
  or "AI settings opened"; at a plain launch it MUST make zero connections.
- **FR-003**: Each request MUST use a short timeout (at most 2 seconds) and the existing guarded transport in
  local-only network mode; a whole detection run MUST finish within a bounded time (ports x endpoints x timeout).
- **FR-004**: Detection MUST read the loaded model(s) and the loaded context length from LM Studio's native model
  list (current documented endpoint first, the older beta endpoint second) and fall back to the OpenAI-compatible
  model list (context unknown).
- **FR-005**: Embedding models MUST be excluded from offers (by reported type, or by "embed" in the id).
- **FR-006**: The offer MUST carry parameters derived through the shared derivation seam (MG-588); the interim
  derivation MUST produce values accepted by the existing local settings validation.
- **FR-007**: Accepting an offer MUST only update the provider settings (provider, model, endpoint, context,
  output limit, timeout, tool support); it MUST NOT send any chat request.
- **FR-008**: Failures MUST be typed: not allowed, no server, token required, no chat model, malformed, consent
  required, cancelled, several models (no loaded state, more than one chat model).
- **FR-009**: Detection results MUST NOT be persisted; only an accepted offer is saved (as provider settings).
- **FR-010**: Detection MUST be cancellable and run off the GUI thread when started from the studio.
- **FR-011**: An optional stored LM Studio token (MG-178 Credential Manager target) MUST be used when present and
  redacted from every message.

### Key Entities

- **Detected local model**: id, display name, kind (chat or embedding), loaded or not, loaded context length (0 =
  unknown), maximum context length, tool-use training flag, endpoint.
- **Detection result**: state, the probed endpoints, the detected models, the primary offer (optional), elapsed time.
- **Local model offer**: label "Use local model <name>", endpoint base URL, model id, derived parameters.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the owner-shaped fixture (66048-token Qwen model loaded), the offer carries exactly 66048 as context
  length and needs zero manual entries.
- **SC-002**: At a plain launch, detection makes 0 connections (counted by the scripted server).
- **SC-003**: 100% of probe requests target 127.0.0.1 (checked on every recorded request).
- **SC-004**: With nothing listening, detection ends with "no local server found" within 2 seconds per probed port.
- **SC-005**: Embedding models appear in 0 offers across all fixtures.

## Assumptions

- LM Studio's documented native list (REST v1, LM Studio 0.4.0+) reports loaded instances with their context length;
  the older beta list reports `state` and, on current builds, `loaded_context_length` (observed on the owner's setup,
  not documented on the v0 page); both are read, v1 first.
- The start screen (MG-586) shows the offer through the detector's signal; until it lands the AI settings page
  (MG-591) shows it.
- Tests use scripted loopback servers labelled mock; no request is ever sent to a real LM Studio by tests.

## Non-goals

- Starting, installing, downloading or loading models; contacting LM Studio's model catalogue.
- Network discovery beyond 127.0.0.1 (no LAN scan, no mDNS).
- Benchmarking the local model or claiming any musical result from it.
