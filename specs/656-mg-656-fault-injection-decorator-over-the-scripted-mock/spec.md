# Feature Specification: Fault-injection decorator over the scripted mock provider

**Feature Branch**: `feat/mg-656-fault-injection`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-656 (R6-032) Fault-injection decorator over the scripted mock provider. Why: theme T4 (Provider fault injection, re-check gate and revision strategies); enables the experiments of theme T4. Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: every provider experiment can be dry-run offline. Acceptance scenarios: Dry runs of every provider arm complete at 0 USD with label `mock`; mock results are never reported as model results. Failure that must be detectable: A mock result is reported without the mock label."

## Clarifications

### Session 2026-12-04

- Q: Does the fault-injection provider use the network? → A: None; in-process.
- Q: Why not a new mock class? → A: ScriptedModelProvider, MockProvider, RecordingProvider and ReplayProvider already exist; only the fault schedule is missing.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Dry-run a provider experiment arm offline with declared faults (Priority: P1)

An experiment runner (a person or an agent driving the MidiGenesis CLI and MCP tools) needs to rehearse every provider arm of a theme T4 experiment (provider faults, the re-check gate, revision strategies) before any real model is used. It declares a fault schedule (which call gets which fault: a refusal, malformed output, a truncated stream, a timeout, a rate limit (HTTP 429), a server error (HTTP 5xx), an uncertain delivery, extra latency or a reported token usage) and runs the arm against the authored mock replies. Every call returns either the authored reply or the declared fault, deterministically, offline, at 0 USD.

**Why this priority**: Without it, the T4 experiments cannot be rehearsed or pipeline-checked offline; it is the feature's whole value.

**Independent Test**: Run the named test `core.r6_mock_provider`: it runs each fault class on a fixed schedule against authored replies and checks the returned error, latency and cost records.

**Acceptance Scenarios**:

1. **Given** authored mock replies and a schedule that declares one fault class for call N, **When** the arm sends call N, **Then** the response is the declared fault (the failure kind and stable failure code of that class, with the declared HTTP status for 429/5xx) and every other call returns its authored reply unchanged.
2. **Given** a schedule with every fault class, **When** the arm runs to the end, **Then** each call's fault record names the call number, the fault class, the failure code, the simulated latency and a cost of exactly 0 USD, and the same schedule and replies give byte-identical records on a second run.
3. **Given** a schedule declaring an uncertain delivery for a call, **When** that call is sent, **Then** the call is reported as uncertain and the provider never sends it again by itself (no automatic resend).
4. **Given** a schedule declaring extra latency or a reported token usage for a call, **When** that call is sent, **Then** the record carries that latency and token usage while its cost stays 0 USD, and no real waiting or network contact happens.

---

### User Story 2 - Mock results are always labelled `mock` (Priority: P1)

Anyone reading an experiment manifest, audit record or result must be able to tell that a dry run used no real model. Every response and every record produced through the fault-injection provider carries the label `mock`, and the provider always declares itself a mock.

**Why this priority**: The detectable failure of this feature is a mock result reported without the mock label; mock results must never count as model results (constitution: mocks never count as real models).

**Independent Test**: `core.r6_mock_provider` checks the mock label on every response, success and failure alike, and on the audit record written when the provider is wrapped by the existing session audit recorder.

**Acceptance Scenarios**:

1. **Given** the fault-injection provider over authored replies, **When** any call returns (authored reply or fault), **Then** the response is labelled mock, its provider kind is `mock`, and the provider reports itself as a mock.
2. **Given** the provider wrapped by the session audit recorder, **When** calls are recorded, **Then** every audit record has `mock: true` and provider kind `mock`.
3. **Given** a response or record that lacks the mock label (planted negative case), **When** the label check runs, **Then** the check reports it as a failure.

---

### User Story 3 - Invalid schedules are refused before anything runs (Priority: P2)

A schedule file with an unknown fault class, a call number below 1, an HTTP status outside the class's range, a negative latency or token count, or a non-zero cost is refused with a stable error code, so a typo never turns into a silently fault-free dry run.

**Why this priority**: Protects the validity of every dry run, but the happy path is usable without it.

**Independent Test**: `core.r6_mock_provider` feeds each invalid schedule and checks the refusal code.

**Acceptance Scenarios**:

1. **Given** a schedule with an unknown fault class, **When** it is loaded, **Then** loading fails with a stable error code naming the entry and no provider is built.
2. **Given** a schedule declaring a non-zero cost, **When** it is loaded, **Then** it is refused (mock cost is always 0 USD).
3. **Given** an empty schedule, **When** the arm runs, **Then** every call returns its authored reply (no faults) and is still labelled mock.

### Edge Cases

- Two schedule entries for the same call number: refused at load (ambiguous schedule).
- A schedule that names a call number larger than the number of calls made: the unused entries are reported as not reached, never silently dropped.
- Malformed output: the call succeeds at the transport level but its text is not the authored reply (so downstream validation must catch it); the record still names the fault.
- Truncated stream: partial output is discarded and the call fails with the same failure code the real stream decoder uses for an incomplete stream.
- Cancellation before a call: the call fails as cancelled, labelled mock; it is not a counted call, consumes no fault and no authored reply, and writes no fault record.
- Requests the authored mock would refuse as invalid are refused the same way, labelled mock; faults never hide request validation, and an invalid request is not a counted call (no fault consumed, no record).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide a fault-injection provider that wraps the existing scripted mock provider and returns, per call, either the authored reply or the fault the schedule declares for that call.
- **FR-002**: The fault classes MUST be exactly: `refusal`, `malformed_output`, `truncated_stream`, `timeout`, `rate_limited` (HTTP 429), `server_error` (HTTP 500-599, default 500), `uncertain_delivery`, `latency` and `usage`; each failing class maps to an existing provider failure kind and a stable failure code (no new failure kinds); `server_error` takes the kind the existing HTTP status mapping gives its status (500-503 and other 5xx: server error, 504: timeout, 529: overloaded).
- **FR-003**: Faults MUST come from a declared schedule (a JSON file or the same JSON in memory) listing entries with a 1-based call number (calls are counted in send order, only requests that pass validation and are not cancelled count), a fault class and optional parameters (HTTP status, simulated latency in ms, reported input/output tokens, malformed text); an empty schedule means no faults.
- **FR-004**: The provider MUST always report itself as a mock, stamp every response (success and failure) as mock with provider kind `mock` (the label `mock` means: the response's mock flag is true and its provider kind is `mock`; a fault record's `label` field is `mock`; an audit record of the session audit recorder has `mock: true` and provider kind `mock`), and keep a cost of exactly 0 USD on every call; it MUST NOT contact any network or wait in real time (latency is simulated and recorded only).
- **FR-005**: The provider MUST keep one fault record per call (call number, fault class or `none`, failure kind and code, HTTP status, simulated latency, reported usage, cost 0 USD, delivery outcome `delivered`, `failed` or `uncertain`, label `mock`) and export the records as JSON in call order; records hold no prompt text, answer bodies or credentials.
- **FR-006**: Given the same authored replies and schedule, the responses and the fault-record JSON MUST be identical on every run.
- **FR-007**: An `uncertain_delivery` call MUST be reported as uncertain and never resent by the provider; the provider performs no retries of any kind.
- **FR-008**: Loading a schedule MUST refuse a wrong file format or version, unknown parameters for a class, a `usage` entry without both token counts, unknown fault classes, call numbers below 1, duplicate call numbers, HTTP statuses outside the class's range, negative latency or token counts and any declared cost other than 0, each with a stable error code naming the entry.
- **FR-009**: Schedule entries for calls that were never made MUST be listed as not reached in the record export.
- **FR-010**: The provider MUST be registered through a provider-factory function of the type the core already uses to build one fresh provider per job, so such code can obtain it as a mock provider (each built provider starts at call 1); the existing scripted, replay and plain mock providers keep their behaviour unchanged.
- **FR-011**: A label check MUST report any response or record that lacks the mock label as a failure (the detectable failure of this feature).
- **FR-012**: The feature MUST stay in the Qt-free, network-free core: it runs in-process only, makes zero outbound connections and adds no new reply or replay logic (authored replies come from the existing scripted mock, recorded replies only from the existing replay provider).
- **FR-013**: The feature MUST NOT contact any provider or change offline behaviour: the offline default, provider selection, consent and budget behaviour of the studio stay exactly as before, and every dry run costs 0 USD.
- **FR-014**: An injected fault MUST be a provider response outcome only: the feature adds no provider failure kind, no CLI command, no process exit code and no verdict field; consumers see faults exactly as they see real provider failures.

### Key Entities

- **Fault schedule**: ordered entries (call number, fault class, parameters); declared before the run.
- **Fault record**: what happened on one call (class, failure kind and code, status, simulated latency, usage, cost 0 USD, delivery outcome, label `mock`).
- **Authored replies**: the scripted mock replies that a call returns when no failing fault applies.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 9 of 9 fault classes each produce their declared failure kind, failure code and record on a fixed schedule in the named test `core.r6_mock_provider`.
- **SC-002**: 100% of responses and records produced in the test carry the mock label and 0 USD cost; the planted unlabelled case is reported as a failure.
- **SC-003**: Two runs of the same schedule give byte-identical record exports.
- **SC-004**: 0 outbound connections and 0 real waits: a schedule declaring 60000 ms of simulated latency completes in under 1 second of wall time.
- **SC-005**: Every invalid-schedule case of User Story 3 is refused with its stable error code.

## Assumptions

- Dry runs use authored replies only; recorded replies come only from the existing replay provider, which this feature does not change.
- The provider is used in-process by experiment runners and tests; studio CLI exposure of providers is a later feature (R6-063).
- No studio CLI surface, exit codes or `result.outcome` verdicts are added here (R6-061 table unchanged).
- Simulated latency is reported in records and audit-compatible fields; it is never slept.
- Out of scope (preamble P2): Debug builds, paid or live-local provider calls, ledger and paper edits.

## Dependencies

- Existing scripted mock provider, session audit recorder and provider failure taxonomy (MG-167, MG-180).
- Round 6 bootstrap (R6-001); predecessors R6-249, R6-250 are not needed for this in-process provider.
