# Feature Specification: MG-178 Local Qwen / LM Studio

**Feature Branch**: `main` (spec directory `178-mg-178-local-qwen-lm-studio`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-178 Local Qwen / LM Studio: Retain OpenAI-compatible localhost provider, optional explicit approved remote compatible backend. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock loopback and remote policy tests; real local model separate. Use existing MidiGenesis code and preserve historical gates."

Lead context (2026-11-30): the owner intends to run a ~27B instruct model in LM Studio for the later
real run (MG-181). No model id may be hardcoded in code or defaults; models come from settings or the
local server's model list. The local path must offer a configurable context length and output
limit, JSON-schema structured output, tool calls where the model supports them (clean refusal when
not), and generous but bounded timeouts for first-token latency of a large local model.

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. No real model or LM Studio installation is used; MG-181 stays
owner-blocked.

- Q: How is the input size estimated for the context-length check before sending? → A: With the same pessimistic estimate as the MG-176 budget (about one token per two characters plus a per-turn allowance); it is labeled an estimate, the check only runs when the user set a context length, and the user can raise the setting.
- Q: Where does the optional local server token live and under which name? → A: In the Windows Credential Manager under `MidiGenesis/compatible-token/<host>:<port>` (one per endpoint); MidiGenesis never writes it to settings or logs; tests use an in-memory store, not the real Credential Manager.
- Q: Does a missing token block requests to a loopback server? → A: No. The token is optional; when the server demands one it answers 401, which becomes a typed authentication failure with the hint to add the token.
- Q: How is "remote policy" demonstrated without a real remote host? → A: With refusal paths that happen before any connection (local-only mode, plain HTTP to a remote host, host not allowlisted, consent missing, allowlisted name resolving to a private address via an injected resolver) and request counters on a loopback server proving zero connections.
- Q: What is the default request timeout of the LM Studio preset and its allowed range? → A: 300 000 ms (5 min) by default; 1 000 to 900 000 ms allowed; the model-list request uses min(timeout, 30 s).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Use a model running in LM Studio on this computer (Priority: P1)

A user runs LM Studio (or another OpenAI-compatible server) on this computer, loads a model of their
choice, and points MidiGenesis at the local server. MidiGenesis lists the models the server reports
so the user can pick one (nothing is preselected, nothing is downloaded), then sends planning and
critique requests to it. No consent prompt or API key is needed for this computer, and nothing
leaves the machine.

**Why this priority**: The local provider is the privacy-preserving way to use a model and must be
retained and made practical (feature scope).

**Independent Test**: A local test server on this computer answers the model list and a chat
completion; with the "local only" network setting MidiGenesis lists the models, sends a request to
the chosen one and parses the answer; with the network "offline" setting it makes zero connections.

**Acceptance Scenarios**:

1. **Given** a local server reporting models A and B, **When** the user asks for the model list, **Then** both ids are shown in server order and none is selected automatically.
2. **Given** a selected model, **When** a request is sent, **Then** the request names exactly that model and the answer is parsed (text, tool calls, usage when reported).
3. **Given** no server running at the configured address, **When** the list or a request is attempted, **Then** a typed "connection failed" result says to start the local server; nothing hangs beyond the timeout.
4. **Given** the network setting "offline", **When** anything is attempted, **Then** zero connections are made.
5. **Given** a local server that requires an API token (LM Studio "Require Authentication"), **When** the user stored a token, **Then** it is sent as a bearer token; without it a typed "authentication" failure explains what to do; the token never appears in messages.

---

### User Story 2 - Fit a large local model (Priority: P1)

A large instruct model needs room: the user can set the model's context length, the output limit and
a request timeout suitable for slow first tokens (default 5 minutes, bounded to 15 minutes). Requests
that cannot fit the configured context are refused before sending with "context exhausted".
Structured output (a JSON schema the answer must follow) is requested in the server's
OpenAI-compatible form; tool definitions are sent only when the user has not marked the model as
lacking tool support, otherwise the request is refused cleanly as "unsupported" before sending.

**Why this priority**: Lead requirement for the planned ~27B local model.

**Independent Test**: With a context length of 1000 tokens and an output limit of 800, a long
request is refused without any connection; with tool support switched off a request with tools is
refused as unsupported with zero connections; structured output requests carry the JSON schema.

**Acceptance Scenarios**:

1. **Given** context length C and output limit M, **When** the request's estimated input + M exceeds C, **Then** it is refused as context exhausted before sending.
2. **Given** tool support off, **When** a request carries tools, **Then** it is refused as unsupported and no connection is made.
3. **Given** an output schema, **When** a request is sent, **Then** the body carries a JSON-schema response format with the schema.
4. **Given** a timeout of 0, 500 ms or 2 hours, **When** the configuration is validated, **Then** it is rejected (allowed range 1 s to 15 min).

---

### User Story 3 - Approved remote compatible backend, explicitly (Priority: P2)

A user may instead use an OpenAI-compatible server on another computer: on the studio network (an
explicitly approved private address) or a remote HTTPS host the user added to the allowlist. Such a
backend requires the approved network mode, HTTPS for remote hosts, the user's consent for that
destination and model, and passes the DNS-rebinding checks. It is never used as a silent fallback.

**Why this priority**: Optional per the feature description; the policy already exists (MG-139,
MG-170, MG-171) and must be proven for this provider.

**Independent Test**: Policy tests only (no real remote host): remote URL in local-only mode,
plain HTTP to a remote host, a host not in the allowlist, missing consent, and an allowlisted name
resolving to a private address are all refused with zero connections and distinct codes.

**Acceptance Scenarios**:

1. **Given** "local only" mode, **When** a remote URL is used, **Then** the request is refused before any connection.
2. **Given** approved-remote mode with an allowlisted HTTPS host but no consent, **Then** consent is required and nothing is sent (the model list too).
3. **Given** an allowlisted host whose name resolves to a private address, **Then** the request is refused (DNS rebinding protection) with zero connections.
4. **Given** a remote compatible backend as fallback, **Then** it is refused (MG-177).

### Edge Cases

- The model list is empty (no model loaded): shown as empty with a hint to load a model in the server.
- The model list is malformed or not JSON: typed malformed response.
- More than 500 models listed: the list is truncated at 500 (bounded allocation).
- The server answers the model list with 401: typed authentication failure (token needed).
- A model that answers tool calls as plain text instead of structured calls: returned as text; no invented tool call.
- The configured model is not among those listed: requests still use the configured id (servers may load models on demand) and the server's error, if any, is typed (not found).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The OpenAI-compatible provider MUST remain available for loopback servers without consent or credential, governed by the existing networking policy (offline default).
- **FR-002**: The system MUST list a compatible server's models via its model-list endpoint through the single guarded transport (same policy, consent, TLS, redirect, size and timeout rules), returning ids in server order, at most 500.
- **FR-003**: No model id MUST be built into code or defaults; requests use the user-selected model; an empty selection is refused before sending.
- **FR-004**: An optional per-endpoint API token MUST be read from the Windows Credential Manager on demand, sent as a bearer token, and never appear in failures, logs or settings files.
- **FR-004a**: The token target name is `MidiGenesis/compatible-token/<host>:<port>`; the token is optional and a 401 answer is a typed authentication failure.
- **FR-005**: The endpoint configuration MUST support context length (tokens, 0 = unknown), output limit, request timeout (1 s to 15 min; local preset default 5 min) and flags for tool support and structured-output support; validation rejects out-of-range values.
- **FR-006**: Requests that cannot fit the configured context (estimated input + output limit > context length) MUST be refused before sending as context exhausted; requests with tools or schemas the endpoint does not support MUST be refused as unsupported before sending.
- **FR-007**: A preset for LM Studio MUST provide the documented example address (loopback, port 1234, path /v1), the local timeout default and no model id; the user can change everything.
- **FR-008**: Remote compatible backends MUST require approved-remote mode, HTTPS (or an explicitly approved private-network profile), allowlisting, consent and the DNS checks; refusals happen before any connection.
- **FR-009**: Real-model validation (an actual model in LM Studio) is out of scope and MUST be recorded as owner-run (MG-181); mocks never count as real models.

### Key Entities

- **Endpoint configuration**: base URL, selected model, context length, output limit, timeout, tool and structured-output support flags, network settings, consent check, optional token source.
- **Model list**: ordered model ids reported by the server (max 500), plus a typed failure.
- **Local server preset**: name, example base URL, default timeout, notes; no model.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Against a local test server, model listing and a chat request both succeed with zero consent prompts and zero credentials.
- **SC-002**: Every remote-policy refusal scenario (at least 5) makes zero connections.
- **SC-003**: Configuration checks reject 100% of out-of-range values listed in US2/AC4.
- **SC-004**: With no server running, the result is a typed connection failure within the configured timeout.
- **SC-005**: No model id appears in code defaults or presets (asserted by test).
- **SC-006**: All pre-existing local provider and LLM client tests still pass.

## Assumptions

- LM Studio facts verified on 2026-11-30 (research.md): OpenAI-compatible endpoints include `GET /v1/models` and `POST /v1/chat/completions`; examples use `http://localhost:1234/v1`; authentication is off by default and, when enabled, clients send `Authorization: Bearer <token>`; structured output via `response_format` `json_schema`; tools via `tools` with `type: function`, calls in `choices[0].message.tool_calls`, `finish_reason` `tool_calls`; models without native tool support get a default prompt-based tool mode whose output may come back as plain text.
- The port 1234 is used because the official examples use it; it is a preset, not an assumption about the user's installation.
- No LM Studio installation is required for tests; no model is downloaded by MidiGenesis.
- Non-goals: downloading or managing models, LM Studio's own non-OpenAI REST API, streaming (MG-175), GUI settings page (MG-172 owns the settings UI; this feature provides the service API).
