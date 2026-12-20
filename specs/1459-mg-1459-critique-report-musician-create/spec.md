# Feature Specification: Critique report with the local Qwen critic (MG-1459, AC-2)

**Feature Branch**: `feat/g-critique-2`

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-1459 "critique report, musician: create", kept part AC-2 only (AC-1, the before/after audition, moved to MG-3779 by the lead split of 2026-12-20): "`studio critique run --provider local:qwen` runs the critic against a loopback LM Studio model under the consent rules; when no local model is reachable it is refused as unavailable with exit 7, and it never falls back to a remote provider. Test cli.studio_critique.local_qwen [fail: The run silently falls back to a remote provider, or crashes instead of being refused.]"

## Clarifications

### Session 2026-12-20

- Q: Is reachability checked with a separate probe request before the critique, or by the critique's own single request? → A: By the single commentary request only; no separate probe. If its connection fails before any byte is sent, the run is refused as unavailable (exit 7); there is still at most one connection attempt.
- Q: Does the local critic also reach MCP or the in-app window through this feature? → A: No; only the `studio critique run` command line of the networked host (`midigenesis_ws`). The Qt-free `mg_studio` host refuses with `studio.host.no_local_model`.
- Q: Is a budget session or a provider census record needed for the local critic? → A: No; 0 USD, as for `critique s5a`. Consent is still required before the first connection.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Critique a song with my own local model (Priority: P1)

A musician who runs LM Studio with a Qwen model on this computer asks the studio command line for a critique of the current
song with `studio critique run --provider local:qwen`. The measured findings are the same as the offline critique; the local
model adds its short commentary. Nothing leaves the computer.

**Why this priority**: It is the whole kept acceptance: the critique report made by the local critic.

**Independent Test**: With consent recorded for a planted loopback stand-in server on its own port, the command exits 0, the
stand-in receives exactly one request, and the recorded critique names the local provider, the endpoint and the model.

**Acceptance Scenarios**:

1. **Given** consent is recorded for the loopback server and model, **When** the musician runs `studio critique run --provider local:qwen --endpoint <loopback>`, **Then** the command exits 0, sends one request to that server, records one staged critique whose findings equal the offline critique of the same revision, and its provenance says provider class `local`, remote false, cost 0 USD, with the endpoint and model.
2. **Given** no consent is recorded for that server and model, **When** the command runs, **Then** it is refused with `studio.consent.required` (exit 8), no connection is made and nothing is recorded.

---

### User Story 2 - Refused, never switched, when the local model is not there (Priority: P1)

When LM Studio is not running, the musician gets a clear refusal, not a crash and not a silent switch to another provider.

**Why this priority**: The acceptance's failure condition is exactly this case.

**Independent Test**: Point the command at a closed loopback port with consent recorded: it exits 7 with
`studio.provider.unavailable`, records nothing, and no other provider is contacted.

**Acceptance Scenarios**:

1. **Given** consent is recorded and no server listens on the endpoint, **When** the command runs, **Then** it exits 7 with `studio.provider.unavailable`, says nothing was sent, nothing is recorded, and the result names no other provider.
2. **Given** an endpoint that is not loopback, **When** the command runs, **Then** it exits 7 with `studio.provider.not_loopback` before any connection.
3. **Given** a host program with no network code (the Qt-free `mg_studio`), **When** the command runs, **Then** it exits 7 with `studio.host.no_local_model` and nothing is sent.
4. **Given** a cloud key variable is set in the environment, **When** the local server is unreachable, **Then** the result is the same refusal (exit 7) and no remote provider is contacted.

### Edge Cases

- A local provider other than `local:qwen` (for example `local:other`) or a cloud provider: refused as today with `studio.provider.unavailable_in_cli` (exit 7).
- `--critic independent` together with `--provider local:qwen`: usage error (exit 2), as today for any provider with the independent critic.
- `--endpoint`, `--model` or `--timeout-s` without `--provider local:qwen`: usage error `studio.usage.local_option` (exit 2).
- `--dry-run`: consent and loopback checks run, nothing is sent and nothing is recorded.
- The server answers with an error after the request was sent: provider failure (exit 10), never retried or resent, nothing recorded.
- A redirect from the server: refused as not loopback (exit 7), not followed.
- The commentary claims listening to audio: dropped as for the other role critics; the findings stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio critique run` MUST accept `--provider local:qwen`, which selects the role critic (no `--critic` needed); `--critic role --provider local:qwen` is the same.
- **FR-002**: The command MUST accept `--endpoint` (default `http://127.0.0.1:1234`), `--model` (default `qwen/qwen3.8-27b`) and `--timeout-s` (1 to 900 seconds, default 300) for the local critic, with the same endpoint rules as `studio critique s5a` (http only, no user information, a valid port).
- **FR-003**: Before any connection the command MUST find a consent grant recorded by the studio window for that server and model under the current local consent text; without one it MUST refuse with `studio.consent.required` (exit 8). The command line never asks.
- **FR-004**: The command MUST refuse an endpoint whose host is not loopback (127.0.0.1, ::1 or localhost) with `studio.provider.not_loopback` (exit 7) before any connection; the host MUST also refuse a redirect or a non-loopback resolution.
- **FR-005**: The local critic MUST make no probe or extra connection and MUST send at most one request (the critic's commentary request), never retry or resend it, and never send it to any other provider.
- **FR-006**: When the local server cannot be reached and nothing was sent, the command MUST refuse with the new code `studio.provider.unavailable` (exit 7), say that nothing was sent and that no other provider is tried, and record nothing.
- **FR-007**: A host without network code MUST refuse with `studio.host.no_local_model` (exit 7).
- **FR-008**: On success the command MUST record one critique (state `staged`, critic `role`) whose findings are the offline measured findings of the revision, and whose provenance names provider class `local`, `remote` false, `is_mock` false, `cost_usd` 0, the endpoint, the model and whether the request was sent.
- **FR-009**: A server failure after sending (error status, timeout) MUST exit 10 with a `studio.provider.*` code, not retried, nothing recorded.
- **FR-010**: The behaviour of `studio critique run` without `--provider local:qwen` MUST stay unchanged.
- **FR-011**: The command reference (catalog) MUST describe the new options and the exit 7 refusal.

### Key Entities

- **Critique record** (`mg.studio.critique/1`): the existing record; its provenance gains the local provider's endpoint, model and `sent` flag.
- **Local consent grant**: the grant the studio window records for an OpenAI-compatible server and model (MG-896 consent store).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test `cli.studio_critique.local_qwen`, the success case makes exactly 1 request to the stand-in and exits 0.
- **SC-002**: The unreachable case exits 7 with `studio.provider.unavailable` and records 0 critiques, in 100% of runs.
- **SC-003**: The no-consent and non-loopback cases make 0 connections.
- **SC-004**: The existing critique tests (`core.r6_studio_critique_run`, `cli.r6_studio_critique`) still pass; their one case that expected `local:qwen` to be refused as `studio.provider.unavailable_in_cli` now names another local provider (`local:other`), which is still refused that way.

## Assumptions

- The local consent grant recorded for `studio critique s5a` (whole plan) covers the smaller critique commentary request (summary and up to 24 located findings); the same grant is reused.
- "Unreachable" means the connection failed before any part of the request left the program; an error after sending is a provider failure (exit 10), not "unavailable".
- Tests use only a planted loopback stand-in server on its own port and a scratch consent store; no real LM Studio and no provider is contacted. The stand-in's reply is never a model result.
- 0 USD: the local model is free; no budget session is needed, as for `critique s5a`.
