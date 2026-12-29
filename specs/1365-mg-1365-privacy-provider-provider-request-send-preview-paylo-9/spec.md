# Feature Specification: No proxy bypass, local reading of the sentence, budgeted role calls (MG-1365, CAP-0079)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1365 "Privacy/provider: provider request (send preview, payload, egress), system: interact". AC-1: close the redirect and proxy allowlist bypasses (fail mode: following redirects or honouring the proxy variable). AC-2: process free text locally before a cloud call and log the share kept local (fail mode: free text sent to the cloud with no log entry). AC-3: set a role call's token limit from its budget, so the call is sent with the budgeted limit and no tool call is truncated. Tests `backlog.cap_0079.ac01..ac03`.

## What already exists on main

- Redirects are never followed and redirect targets are judged by the allowlist (MG-139, MG-1358, MG-3303).
- Requests to this computer never go through a proxy (MG-1196). Approved remote hosts still use this computer's proxy settings. AC-1 calls this a bypass, because a proxy variable can route an approved request through a host that is not on the allowlist; the lead's ruling of 2026-12-24 keeps it (FR-001).
- The proof E sentence is read locally first (MG-3602 `localBrief`) and its personal details are flagged (MG-3450). The interpreter request still sends the whole sentence, and no log line records how much stayed local.
- The tool loop has an output budget that caps each request's limit and withholds tools when too little is left, so a tool call is never cut off (MG-1954). No studio role task turns it on.

## Clarifications

### Session 2026-12-22

- Q: Does the interpreter request still carry the whole sentence? → A: yes; the model needs it, and changing the request text would change stored runs. The local reading runs first and the log line records its share; the request text is unchanged.
- Q: Where does a role task's output budget come from? → A: a new role-task option (output budget in tokens, minimum for a tool call default 128), off by default, so requests stay byte-identical unless it is set.
- Q (2026-12-25, outside converge): How are the request limits of FR-004 measured? → A: By the budget session's own record. It
  books the output limit of every request before it is sent, so the test reads each request's limit there.
- Q: Where is the proxy option stored? → A: Superseded 2026-12-24 (lead ruling for research R161): no proxy option is built; the
  passed rule of FR-001 stands and any per-provider proxy option waits for the owner.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A request to this computer or an approved LAN server never goes through a proxy (Priority: P1)

Reworded 2026-12-24 under the lead's ruling for research R161: the passed rule stands (MG-1196, MG-4072). A person's computer
has HTTPS_PROXY set. A request to a model on this computer or to an approved local-network server goes straight to that
endpoint and never through the proxy. A request to an approved remote provider keeps this computer's proxy settings, as today.
A per-provider "no proxy" option for remote providers is not built; it waits for the owner.

**Independent Test**: the proxy choice for planted loopback and approved-LAN decisions is "none"; end to end on 127.0.0.1, with
HTTPS_PROXY and HTTP_PROXY pointing at a fake proxy, the proxy sees 0 connections. A 302 to an unlisted host is still refused.
(No real remote endpoint is contacted.)

**Acceptance Scenarios**:

1. **Given** a proxy variable set, **When** a request goes to a loopback or approved-LAN endpoint, **Then** the proxy gets no connection.
2. **Given** an approved remote provider, **When** a request is sent, **Then** this computer's proxy settings apply as today (unchanged).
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
- A sentence over 4000 characters: refused as today.
- A reply that does not report usage: tools are withheld from then on (MG-1954 rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The passed proxy rule stands (src/qt/llm.cpp:397-399, src/qt/netpolicy.cpp `requestGoesDirect`; MG-1196, MG-4072): a request to
  this computer or to an approved LAN server goes to the admitted endpoint itself, never through a system, environment or
  application proxy; a request to an approved remote host keeps the proxy settings of this computer. No per-provider "no
  proxy" option is built: it is parked as an owner item (lead ruling 2026-12-24 for research R161).
- **FR-002**: Redirects MUST stay refused (existing).
- **FR-003**: Before a brief send, the sentence MUST be read locally. One log line with the explicit field count, the total field count, the sentence length and the share MUST be written before the send. A send without that line is refused.
- **FR-004**: When the role-task output budget option is set, studio role tasks MUST run with that output budget and a minimum for a tool call (default 128). Request limits MUST NOT exceed what is left, and no truncated tool call MAY run.
- **FR-005**: Tests use loopback fake servers and scripted providers only, and they never count as real models.

### Key Entities

- **Per-provider proxy option**: not built; parked as an owner item (FR-001).
- **Local-share log line**: explicit fields, total fields, sentence length, share; no words.

## Success Criteria *(mandatory)*

- **SC-001**: For a planted loopback decision and a planted approved-LAN decision the proxy chosen is none (2 of 2), and a
  loopback fake proxy named by HTTPS_PROXY and HTTP_PROXY sees 0 connections for a request to a loopback provider; an approved
  remote decision keeps the system proxy (the passed rule, unchanged).
- **SC-002**: 1 local-share line per brief send. The planted unlogged send is refused.
- **SC-003**: 0 requests over the remaining budget, and 0 truncated tool calls run.

## Assumptions

- "Kept local" means the brief fields the local reading found as explicit values (the reading records fields, not character spans). The log holds counts only, never words (MG-3450 rule).
- MG-1196's rule stands: approved remote hosts keep this computer's proxy settings. A way to skip the proxy for them is not
  built; it is parked for the owner (FR-001).
- The request preview display belongs to G019 (agent-spec-3). This feature only writes the log line.
- About 3 hours. No metric rows. No GUI part.
