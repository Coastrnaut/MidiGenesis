# Feature Specification: Tool-result redaction and loopback-bind check

**Feature Branch**: `feat/mg-660-privacy-redaction`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-660 (R6-047) Tool-result redaction and loopback-bind check. Why: theme T10 (Privacy measurement); informs paper reasons C10-R2, C10-R1, C10-R3 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: tool results follow the same privacy path (C10-R2). Acceptance scenarios: planted secrets in tool results are redacted; non-loopback bind raises a warning. Failure that must be detectable: a planted secret reaches a payload."

## Clarifications

### Session 2026-12-04

- Q: Block or warn on a non-loopback bind? → A: Warn and require consent; no silent connect.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tool results never carry secrets to a model (Priority: P1)

A person (or an agent acting for them) lets an AI role use the musical tools. Each tool answer is sent back to the model in the
next request. Whatever a tool answer contains (an API key, a token, an e-mail address, a file path, a listed personal term,
a JSON field named like a secret), the request that leaves the privacy layer carries placeholders instead, exactly as
the person's own text does, and an over-long tool answer is cut to the same per-turn limit.

**Why this priority**: tool answers are the one part of a request the person never typed or saw; a secret there would leave
the computer unnoticed. This is the C10-R2 behaviour the paper relies on.

**Independent Test**: plant secrets in tool answers (and in an earlier tool call's input) of a request, send it through the
privacy layer to a recording test provider, and search the recorded payload for every planted value.

**Acceptance Scenarios**:

1. **Given** a request whose tool answer contains a Claude-style key, a bearer token, a registered session secret, a
   listed secret, an e-mail address, a Windows path, a Unix home path and a listed personal term, **When** it is sent
   through the privacy layer, **Then** the recorded payload contains none of the planted values and the redaction report
   counts each category.
2. **Given** a tool answer that is JSON with fields named `api_key`, `access_token`, `password`, `secret` or
   `authorization` holding string values, **When** it is sent through the privacy layer, **Then** each such value is replaced by
   `[secret]`, the JSON stays valid, and the field names stay; a field named plainly `token` (a revision token the
   model must echo back) is left unchanged (negative case).
3. **Given** a tool answer containing a widely used third-party key format (an OpenAI-style `sk-` key, a GitHub token, an
   AWS access key id or a Slack token), **When** it is sent through the privacy layer, **Then** the key is replaced by
   `[secret]`.
4. **Given** an earlier assistant turn whose tool call input holds a planted secret in a string value, **When** the
   conversation is sent again, **Then** the input's string value is redacted and its keys and structure are unchanged.
5. **Given** a tool answer longer than the per-turn limit, including one marked as an error, **When** it is sent,
   **Then** it is cut to the limit with the truncation marker and the report says it was truncated.
6. **Given** a tool answer with musical text only (chords such as C/G or V/V, meter 4/4, note names, numbers), **When** it
   is sent, **Then** it is unchanged (negative case: no false redaction).

---

### User Story 2 - A "local" model server that is reachable from other computers is never treated as local (Priority: P1)

A person points the studio at a local model server. The studio does not trust the profile's label "local": it looks at
the addresses the endpoint host resolves to and, when known, the addresses the server listens on. If any of them is not
a loopback address (for example the server listens on all interfaces, or "localhost" resolves to a network address), the
studio raises a warning that names the address and requires the person's consent before contacting it; it never
connects silently.

**Why this priority**: the offline-by-default and consent claims (C10-R1, C10-R3) depend on "local" meaning "this
computer only". A server bound to every interface exposes the person's prompts and songs to the local network.

**Independent Test**: feed the check fixed observations (resolved and listening addresses) without any network access and
compare the warnings and the consent decision to the expected ones.

**Acceptance Scenarios**:

1. **Given** a local profile whose server listens on `0.0.0.0` (or `::`), **When** the bind check runs, **Then** a warning
   with code `ai.local.bind_all_interfaces` is raised naming the address, and consent is required.
2. **Given** a local profile whose server listens on a network address such as `192.168.1.20`, **When** the bind check
   runs, **Then** a warning with code `ai.local.bind_non_loopback` is raised and consent is required.
3. **Given** a local profile whose host name resolves to a non-loopback address, **When** the bind check runs, **Then** a
   warning with code `ai.local.resolves_non_loopback` is raised and consent is required, even though the profile says
   it is not remote.
4. **Given** a bind observation whose host is a name (for example `localhost`) with no resolved addresses supplied,
   **When** consent is decided with the bind check, **Then** consent is required (unknown is not proven loopback), a
   warning with code `ai.local.bind_unknown` is raised, and the name is not resolved by the check.
5. **Given** a local profile whose host resolves only to `127.0.0.1` / `::1` and whose server listens only on loopback
   addresses, **When** the bind check runs, **Then** no warning is raised and the existing loopback exemption applies
   (negative case).
6. **Given** a Claude profile, an offline profile or the mock provider, **When** consent is decided with the bind check,
   **Then** the answer is the same as without it (Claude always requires consent; offline and mock never do).

---

### User Story 3 - Allowlisted and user-added hosts are audited for relay endpoints (Priority: P2)

An experiment runner or a person reviews the hosts the studio may contact. The audit flags any host that is a known
public relay or tunnel service (for example ngrok, Cloudflare quick tunnels, localtunnel, serveo, localhost.run,
pagekite, Tailscale Funnel), because such a host forwards requests to a third computer the person cannot see.

**Why this priority**: a relay host defeats the "this computer or an approved host" claim; it is an audit aid, not a block.

**Independent Test**: audit a fixed list of hosts and compare the flagged hosts and codes to the expected ones.

**Acceptance Scenarios**:

1. **Given** a host list containing `abc123.ngrok-free.app` and `my-tunnel.trycloudflare.com`, **When** the audit runs,
   **Then** each is flagged with code `ai.host.relay_endpoint` and the relay service named.
2. **Given** a host list containing `api.anthropic.com`, `127.0.0.1` and `localhost`, **When** the audit runs, **Then**
   nothing is flagged (negative case).
3. **Given** a host that only contains a relay name as part of another label (for example `notngrok.example.com`),
   **When** the audit runs, **Then** it is not flagged (suffix match on whole labels only).

### Edge Cases

- A secret split across a JSON escape (for example a path written with doubled backslashes) is still redacted.
- A tool answer so long or unbroken that pattern matching fails is withheld or shortened, never sent unchecked (existing
  MG-488 rule applies to tool answers too).
- IPv4-mapped IPv6 loopback (`::ffff:127.0.0.1`) counts as loopback; any other mapped address does not.
- An address string that cannot be parsed counts as non-loopback (fail closed).
- Host names are compared case-insensitively and a trailing dot is ignored.
- Redaction placeholders themselves are never rewritten (idempotent).
- Host resolves only to loopback and the listening addresses are not known: no warning (the request stays on this
  computer; the check reports what it is given). Any listening address supplied is always checked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every tool answer sent to a model MUST pass through the same redaction (paths, e-mail addresses, key-like
  secrets, listed and registered secrets, listed personal terms) and the same per-turn length limit as the person's own
  turn text, whatever the provider.
- **FR-002**: String values of JSON fields whose names denote credentials (`api_key`, `apikey`, `api-key`, `x-api-key`,
  `access_token`, `refresh_token`, `auth_token`, `api_token`, `id_token`, `bearer_token`, `session_token`, `password`,
  `passwd`, `secret`, `client_secret`, `authorization`; any case) MUST be replaced by `[secret]` in all text sent to a
  model; field names and JSON validity MUST be kept. A field named plainly `token` is not a credential (product revision
  tokens) and MUST stay unchanged.
- **FR-003**: Widely used third-party key formats MUST be replaced by `[secret]`: OpenAI-style `sk-` keys with at least
  20 letters, digits, `_` or `-` after `sk-`; GitHub tokens `ghp_`/`gho_`/`ghu_`/`ghs_`/`ghr_` followed by at least 20
  letters or digits; AWS access key ids `AKIA` followed by exactly 16 upper-case letters or digits; Slack tokens
  `xoxa-`/`xoxb-`/`xoxp-`/`xoxr-`/`xoxs-` followed by at least 10 letters, digits or `-`.
- **FR-004**: String values inside the tool call inputs of earlier assistant turns MUST be redacted with the same rules;
  keys, numbers, booleans and structure MUST be unchanged.
- **FR-005**: Musical text (chord symbols with slashes, meters, note names, numbers) MUST NOT be redacted.
- **FR-006**: The product MUST provide a bind check that takes the endpoint host, the addresses it resolved to and the
  addresses the server listens on (all supplied by the caller; the check itself makes no connection and no lookup) and
  returns warnings with codes `ai.local.bind_all_interfaces`, `ai.local.bind_non_loopback`,
  `ai.local.resolves_non_loopback` and `ai.local.bind_unknown`, each naming the address concerned.
- **FR-007**: The consent decision for a local-compatible provider MUST, when given a bind observation, require consent
  whenever the bind check raises any warning, regardless of the profile's remote flag; Claude, offline and mock answers
  MUST be unchanged. Without an observation the existing behaviour stays (documented as a known limit).
- **FR-008**: Loopback means `127.0.0.0/8`, `::1` and `::ffff:127.0.0.0/104`; the name `localhost` is loopback only
  through its resolved addresses; unparseable addresses are non-loopback.
- **FR-009**: The product MUST provide a host audit that flags hosts equal to, or ending on a whole label with, a known
  relay or tunnel domain with code `ai.host.relay_endpoint` and the service name. The fixed relay list is: ngrok.io,
  ngrok.app, ngrok-free.app, ngrok.dev, ngrok-free.dev, trycloudflare.com, loca.lt, localtunnel.me, serveo.net,
  serveousercontent.com, localhost.run, lhr.life, lhr.rocks, pagekite.me, ts.net, tunnelmole.net, loclx.io,
  localxpose.io, devtunnels.ms, bore.pub, telebit.cloud. Hosts may be given as bare hosts or origins (scheme, port and
  path ignored).
- **FR-010**: Nothing in this feature contacts any host, resolves names or reads the OS connection table; it stays in the
  Qt-free core and adds zero outbound connections and zero spend.
- **FR-011**: The named tests `core.r6_tool_result_redaction` and `core.r6_loopback_bind_check` MUST cover every acceptance
  scenario above, including the negative cases, and fail if any planted secret reaches the recorded payload. Fixtures
  and evidence logs contain only invented fake values, never a real credential.
- **FR-012**: The feature MUST add no exit code, CLI command or MCP tool; warnings are returned as data (code, subject,
  sentence), never as a failure or an exit status.

### Key Entities

- **Tool answer**: the text a tool returned for one tool call, sent back to the model in the next request.
- **Bind observation**: endpoint host, resolved addresses and listening addresses of a local model server, supplied by the
  caller.
- **Connection warning**: a stable code, the address or host concerned and a plain-language sentence.
- **Payload**: the request exactly as the provider receives it after the privacy layer (system prompt, every turn's
  text, tool answers, tool call inputs and tool descriptions).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the planted secret values (at least 15 distinct values across every category of FR-001..FR-004) appear
  in the recorded payload.
- **SC-002**: 100% of the musical-only negative fixtures pass through unchanged.
- **SC-003**: Each of the 4 non-loopback bind fixtures raises its expected warning code and requires consent; the
  loopback-only fixture raises 0 warnings.
- **SC-004**: Every relay fixture host is flagged and 0 non-relay fixture hosts are flagged.
- **SC-005**: Both named tests pass in the Release suite, and the full Release suite stays green.

## Assumptions

- The privacy layer that wraps every provider (existing) is the single path for model requests; this feature extends what
  it redacts rather than adding a second path.
- Gathering the resolved and listening addresses (name lookup, OS connection table) is the host's job; wiring that into
  the desktop settings is outside this feature and noted as a known limit.
- Warn-and-require-consent is chosen over blocking (Clarification Q1: no silent connect, the person decides).
- The feature contacts no provider and leaves offline behaviour unchanged (Clarification Q2: zero outbound connections,
  0 USD).
- The relay list is a fixed, documented set and may grow in later features.
