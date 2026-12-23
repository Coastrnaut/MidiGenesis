# Feature Specification: No proxy bypass, local reading of the sentence, budgeted role calls (MG-1365, CAP-0079)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1365 "Privacy/provider: provider request (send preview, payload, egress), system: interact". AC-1: close the redirect and proxy allowlist bypasses (fail mode: following redirects or honouring the proxy variable). AC-2: process free text locally before a cloud call and log the share kept local (fail mode: free text sent to the cloud with no log entry). AC-3: set a role call's token limit from its budget, so the call is sent with the budgeted limit and no tool call is truncated. Tests `backlog.cap_0079.ac01..ac03`.

## What already exists on main

- Redirects are never followed and redirect targets are judged by the allowlist (MG-139, MG-1358, MG-3303).
- Requests to this computer never go through a proxy (MG-1196). Approved remote hosts still use this computer's proxy settings. That is the bypass AC-1 names: a proxy variable can route an approved request through a host that is not on the allowlist.
- The proof E sentence is read locally first (MG-3602 `localBrief`) and its personal details are flagged (MG-3450). The interpreter request still sends the whole sentence, and no log line records how much stayed local.
- The tool loop has an output budget that caps each request's limit and withholds tools when too little is left, so a tool call is never cut off (MG-1954). No studio role task turns it on.

## Clarifications

### Session 2026-12-22

- Q: Does the interpreter request still carry the whole sentence? → A: yes; the model needs it, and changing the request text would change stored runs. The local reading runs first and the log line records its share; the request text is unchanged.
- Q: Where does a role task's output budget come from? → A: a new role-task option (output budget in tokens, minimum for a tool call default 128), off by default, so requests stay byte-identical unless it is set.
- Q: Where is the proxy option stored? → A: with the provider's connection settings, default off; settings stored before this feature read as off.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No proxy can carry a request off the allowlist (Priority: P1)

A person's computer has HTTPS_PROXY set to a host that is not approved. A request to an approved provider goes straight to that provider, or is refused. It never goes through the proxy. Someone who needs a corporate proxy can turn on "use this computer's proxy" for one approved provider, and that choice is announced and recorded.

**Independent Test**: the proxy choice for planted admitted-remote decisions is "none" without the option and "this computer's proxy" with it; end to end on 127.0.0.1, with HTTPS_PROXY pointing at a fake proxy, the proxy sees 0 connections. A 302 to an unlisted host is still refused. (No real remote endpoint is contacted; the test has no certificates for one.)

**Acceptance Scenarios**:

1. **Given** a proxy variable set and the option off, **When** a request is sent, **Then** the proxy gets no connection.
2. **Given** the option on for that provider, **When** a request is sent, **Then** the proxy is used and the call record says so.
3. **Given** a redirect, **When** it arrives, **Then** it is not followed (existing).

---

### User Story 2 - The sentence is read locally first and the log says how much stayed home (Priority: P2)

Before the interpreter request, the studio reads the sentence locally. It finds the values it can read itself (tempo, metre, key, genre, lane words). The interpreter request is unchanged, and the brief log records the share of brief fields that the local reading found itself (explicit fields out of all brief fields), with the sentence length.

**Independent Test**: the sentence "funk at 104 bpm in E minor with a slap bass" sent through a scripted interpreter. The log line shows the explicit field count, the total field count, the sentence length and the share. A planted send with no log line fails the check.

**Acceptance Scenarios**:

1. **Given** a sentence, **When** the brief send is prepared, **Then** one log line records the fields found locally and the total, before anything is sent.
2. **Given** the send was prepared without the local reading (planted), **When** it is checked, **Then** the check refuses the send.
3. **Given** a sentence with nothing readable locally, **When** prepared, **Then** the share is 0 and the line is still written.

---

### User Story 3 - A role call stays inside its token budget without cutting a tool call (Priority: P2)

A studio role task runs with a token budget. Each request's limit is set from what is left, and when too little is left for a tool call, the request goes without tools, so no tool call is cut off.

**Independent Test**: a scripted provider that reports usage. With a role budget of 600 output tokens and a minimum of 200 for a tool call, the third request carries a limit of 600 minus what was used, and it goes without tools once less than 200 is left. No reply stopped at the limit carries a tool call that runs.

**Acceptance Scenarios**:

1. **Given** a role budget, **When** each request is sent, **Then** its limit is no higher than the budget that is left.
2. **Given** less than the minimum left, **When** the next request is sent, **Then** it has no tools.
3. **Given** no budget is set, **When** a role task runs, **Then** the requests are byte-identical to today's.

### Edge Cases

- A proxy set for loopback only: unchanged (never used).
- A provider approved without the proxy option and a network that needs a proxy: the request fails as a connection failure, with a message that names the option, and nothing is silently retried through the proxy.
- A sentence over 4000 characters: refused as today.
- A reply that does not report usage: tools are withheld from then on (MG-1954 rule).
- Stored settings without the proxy option read as "off".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Requests to an approved remote provider MUST NOT use a system or environment proxy unless the person turned on the per-provider proxy option. Turning it on is announced and recorded on each call.
- **FR-002**: Redirects MUST stay refused (existing).
- **FR-003**: Before a brief send, the sentence MUST be read locally. One log line with the explicit field count, the total field count, the sentence length and the share MUST be written before the send. A send without that line is refused.
- **FR-004**: When the role-task output budget option is set, studio role tasks MUST run with that output budget and a minimum for a tool call (default 128). Request limits MUST NOT exceed what is left, and no truncated tool call MAY run.
- **FR-005**: Tests use loopback fake servers and scripted providers only, and they never count as real models.

### Key Entities

- **Per-provider proxy option**: off by default; when on, the call record names it.
- **Local-share log line**: explicit fields, total fields, sentence length, share; no words.

## Success Criteria *(mandatory)*

- **SC-001**: For every planted admitted-remote decision with the option off, the proxy chosen is none (1 of 1), and the loopback fake proxy sees 0 connections.
- **SC-002**: 1 local-share line per brief send. The planted unlogged send is refused.
- **SC-003**: 0 requests over the remaining budget, and 0 truncated tool calls run.

## Assumptions

- "Kept local" means the brief fields the local reading found as explicit values (the reading records fields, not character spans). The log holds counts only, never words (MG-3450 rule).
- The proxy change reverses MG-1196's "approved remote hosts keep this computer's proxy settings". **Needs owner ruling**: the conservative default (no proxy) is taken now, under the security rule, with the opt-in as the escape hatch.
- The request preview display belongs to G019 (agent-spec-3). This feature only writes the log line.
- About 3 hours. No metric rows. No GUI part: the per-provider option's settings control is a split for the studio window slot (src/gui).
