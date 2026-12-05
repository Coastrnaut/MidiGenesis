# Feature Specification: Provider, consent and budget commands (offline default, mock and replay)

**Feature Branch**: `feat/mg-685-provider-consent-budget`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-685 (R6-063), preamble S1. Provider, consent and budget commands (offline default, mock and replay). Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C10-R1, C11-R1, C12-R1, C12-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: experiments set provider, consent and budget state explicitly from the command line, and the CLI keeps the offline, no-silent-fallback and at-most-once rules (C10-R1, C12-R3). Basis: Biderman et al. 2024, arXiv:2405.14782. Acceptance scenarios: default state is offline with zero outbound connections; mock runs are labelled `mock` and replay runs `replay` (both isMock true, 0 USD); consent is never recorded without `--i-agree`; a mock timeout, refusal, malformed reply and uncertain delivery each end in exit 10 with the documented state and no second provider call; budget refusal exits 9; acceptance test cli.r6_studio_provider_state_census runs every provider-state case on every provider-capable catalogued command and asserts 0 outbound non-loopback connections, 0 silent fallbacks or provider switches, 0 consent records without the flag and 0 automatic resends. Failure that must be detectable: a consent record appears without the explicit flag, a mock or replay result is unlabelled or carries the other label, a failure switches provider or resends, or an offline run opens a socket."

## Context

Experiment runners drive MidiGenesis only through the `studio` command family (envelope `mg.studio.cli/1`, one exit-code table: 0 ok, 1 internal, 2 usage, 3 I/O, 4 parse, 5 validation, 6 export, 7 refused, 8 consent required, 9 budget, 10 provider failure). Until now no studio command can select a provider, record consent or inspect a budget, so a script cannot set or prove the provider state of a run. This feature adds the `provider`, `consent` and `budget` command groups and one provider-dispatching command, all offline: the only providers they can call are the in-process mock (authored replies plus an optional fault schedule) and replay of a recorded session audit. Nothing contacts a network.

## Clarifications

### Session 2026-12-05

- Q: Which providers do the tests call? → A: None beyond the in-process mock (fault-injection decorator over the scripted mock, R6-032) and replay providers; zero outbound connections; a provider failure exits with the provider-failure code (10) and never falls back silently.
- Q: Can the CLI select real providers? → A: Not in this feature: the studio command library is Qt- and network-free; selecting `claude` (class `cloud`) or `local` exits 7 with `studio.provider.unavailable_in_cli`. The optional host-injected extension is out of pass.
- Q: Where is consent stored? → A: In the song workspace (the project's own per-project record rows, read and written through the workspace service; consent-policy semantics: per scope, affirmative, never implied); never in a CLI configuration file; no credentials in the workspace. The workspace has no dedicated consent table, so the record is a per-project row under the scope `studio.consent` (see plan Assumptions).
- Q: What does replay read? → A: A session audit JSON file read through the existing audit reader and served by the existing replay provider, which already checks the request hash; a request-hash miss is a provider failure (exit 10, error code `studio.provider.replay_diverged` carrying the replay code `replay.diverged`), never a fallback; the replay's redaction flag is carried in the output as `redaction_altered`.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline by default, mock and replay selectable and labelled (Priority: P1)

An experiment runner lists the provider classes, checks a provider selection and sends one request through the studio CLI. Without any provider option the run is offline: nothing is contacted and the result says so. With `--provider mock:<script>` or `--provider replay:<audit>` the run uses the in-process mock or the replay of a recorded session, and every output and manifest carries `provider_class` `mock` or `replay`, `is_mock` true, `live` false and a cost of 0 USD.

**Why this priority**: Every later provider experiment depends on knowing exactly which provider produced a result (reproducibility basis: the exact configuration is recorded with each result).

**Independent Test**: `core.r6_studio_provider_select` (in process) and `cli.r6_studio_provider` (through `midigenesis_ws`).

**Acceptance Scenarios**:

1. **Given** a song project, **When** `studio provider send --prompt ...` runs without `--provider`, **Then** it exits 0 with `result.outcome` `offline`, `provider_class` `offline`, `sent` false and zero provider calls, and needs no consent or budget.
2. **Given** a valid mock script, recorded mock consent and an open budget session, **When** `studio provider send --provider mock:<script>` runs, **Then** it exits 0 with `provider_class` `mock`, `is_mock` true, `live` false, `cost_usd` 0 and exactly one provider call, and the manifest written with `--out` carries the same labels.
3. **Given** a session audit with transcript recorded from the same request, recorded replay consent and an open budget session, **When** `studio provider send --provider replay:<audit>` runs, **Then** it exits 0 with `provider_class` `replay`, `is_mock` true, `live` false, `cost_usd` 0, the recorded reply and `redaction_altered` reported.
4. **Given** a replay audit whose recorded request differs from the one sent, **When** `provider send` runs, **Then** it exits 10 with `studio.provider.replay_diverged` (replay code `replay.diverged` in the message) and no other provider is tried.
5. **Given** any studio host, **When** `studio provider list` runs, **Then** it lists the classes `offline` (default), `mock`, `replay` (available) and `local`, `cloud` (not available in the CLI) with their labels and consent scopes.
6. **Given** `--provider claude:...` or `--provider local:...`, **When** any provider command runs, **Then** it exits 7 with `studio.provider.unavailable_in_cli` and nothing is contacted.
7. **Given** a valid mock script, **When** `studio provider select --provider mock:<script>` runs, **Then** it exits 0 with `result.outcome` `selected`, `stored` false, the labels of scenario 2, the file's SHA-256 and whether consent for `mock` is recorded, and nothing is written.
8. **Given** any studio host, **When** `studio provider show mock` runs, **Then** it exits 0 with the `mock` entry of the list and its rules; an unknown class exits 2 (`studio.usage.provider_class`).
9. **Given** a mock spec naming a missing file or a file that is not a mock script, **When** `provider select` runs, **Then** it exits 3 (`studio.io.provider_file`) or 4 (`studio.parse.provider_file`) respectively.

---

### User Story 2 - Consent recorded only by the explicit flag (Priority: P1)

A runner records consent for one provider scope non-interactively with `studio consent record --scope <scope> --i-agree` and reads it back with `studio consent show`. A provider command whose provider would be called without recorded consent for its scope exits 8 before anything is sent or reserved.

**Why this priority**: Consent is a constitution rule; a record that appears without the explicit agreement would invalidate every later run.

**Independent Test**: `core.r6_studio_consent_flag`.

**Acceptance Scenarios**:

1. **Given** a project, **When** `consent record --scope mock` runs without `--i-agree`, **Then** it exits 2 (`studio.usage.params`) and `consent show` still lists no record.
2. **Given** a project, **When** `consent record --scope mock --i-agree` runs, **Then** it exits 0 and `consent show` lists one record for scope `mock` with the flag `--i-agree`, actor `cli` and the record time.
3. **Given** no recorded consent for `mock`, **When** `provider send --provider mock:<script>` runs, **Then** it exits 8 (`studio.consent.required`), the mock is not called and no budget reservation is made.
4. **Given** consent recorded for `replay` only, **When** a mock run is attempted, **Then** it exits 8 (consent is per scope).
5. **Given** a scope outside `mock` and `replay`, **When** `consent record` runs, **Then** it exits 2 (`studio.usage.scope`) for an unknown scope or 7 (`studio.provider.unavailable_in_cli`) for `local` or `cloud`, and nothing is recorded.

---

### User Story 3 - Budget state and refusal before dispatch (Priority: P1)

A runner opens a named budget session with explicit limits (`studio budget set`), checks whether a request would be admitted (`studio budget check`) and reads limits and usage (`studio budget show`). Every provider call reserves its worst case against that session before dispatch; a reservation that does not fit exits 9 and nothing is sent.

**Why this priority**: The budget rule (reserve before sending, never overspend) must be scriptable so experiments can prove it.

**Independent Test**: `core.r6_studio_no_fallback` (budget cases) and `cli.r6_studio_provider`.

**Acceptance Scenarios**:

1. **Given** a session opened with `--max-requests 1` and one completed mock call, **When** another `provider send` runs, **Then** it exits 9 (`studio.budget.exhausted`), the mock is not called and the session still shows one attempt.
2. **Given** no budget session of the named label, **When** a mock or replay `provider send` runs with consent, **Then** it exits 9 (`studio.budget.no_session`) and nothing is sent.
3. **Given** a session, **When** `budget check` runs for a request, **Then** it exits 0 with `result.outcome` `admitted` or `refused` (naming the dimension) and reserves nothing.
4. **Given** an existing session label, **When** `budget set` runs again for it, **Then** it exits 7 (`ws.service.exists`) and the limits stay unchanged.
5. **Given** mock and replay calls, **When** `budget show` runs, **Then** their recorded cost is 0 USD and every attempt has a terminal state.

---

### User Story 4 - Provider failures end the run without fallback or resend (Priority: P1)

A runner uses a mock fault schedule to inject a timeout, a refusal, a malformed reply or an uncertain delivery. Each ends the command with exit 10, an error code naming the failure and the documented terminal state; exactly one provider call is made, no other provider is tried and nothing is resent.

**Why this priority**: The no-silent-fallback and at-most-once rules are the reliability claims experiments measure.

**Independent Test**: `core.r6_studio_no_fallback`.

**Acceptance Scenarios**:

1. **Given** a mock schedule with a timeout on call 1, **When** `provider send` runs, **Then** it exits 10 with `studio.provider.timeout`, the manifest records `provider_calls` 1, `resent` false, `switched` false, `fallback` false and the attempt state `failed_sent`, and the delivery `failed`.
2. **Given** a refusal on call 1, **Then** exit 10 with `studio.provider.refusal` and the same no-fallback fields.
3. **Given** malformed output on call 1 (a reply that is not a JSON object), **Then** exit 10 with `studio.provider.malformed_reply`; the attempt is `completed` (the reply was delivered) and the reply is not used.
4. **Given** an uncertain delivery on call 1, **Then** exit 10 with `studio.provider.uncertain_delivery`, delivery `uncertain`, attempt `failed_sent` (charged at its reservation) and no resend.
5. **Given** the census of every provider-capable catalogued command and every provider-state case (offline default, mock, replay, mock timeout, refusal, malformed reply, uncertain delivery, consent absent and given by flag, budget exhausted), **When** each case runs as its own process watched from outside, **Then** 0 outbound non-loopback connections are seen, 0 silent fallbacks or provider switches and 0 automatic resends are reported, and 0 consent records exist without the flag (`cli.r6_studio_provider_state_census`).

---

### Edge Cases

- `--dry-run` on `provider send`: every check (provider file, consent, budget admission) runs and nothing is sent, reserved or written; outcome `would_send`.
- `--provider offline` is accepted and equals the default.
- A mock script with fewer authored replies than calls repeats its last reply (existing scripted mock behaviour); a schedule entry beyond the calls made is reported as not reached.
- An exhausted replay audit (more calls than records) exits 10 with `studio.provider.replay_exhausted`.
- An encrypted (DPAPI) audit file is refused with exit 3 (`studio.io.audit_encrypted`) and is never decrypted by the CLI.
- `--out` naming an existing file without `--overwrite` exits 7 before any provider call.
- A rate limit or server error injected by the mock also exits 10 (`studio.provider.rate_limited`, `studio.provider.server_error`) and is never retried by the command.
- `provider send` on the Qt-free host (no persistent store) exits 7 with `studio.host.no_persistent_store`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio family MUST offer `provider list`, `provider show <class>`, `provider select --provider <spec>`, `provider send`, `consent show`, `consent record`, `budget show`, `budget check` and `budget set`, each with a complete catalog record (parameter and output schema, side effect, examples).
- **FR-002**: Offline MUST be the default: without `--provider` (or with `--provider offline`) no provider object is built, nothing is contacted, no consent or budget is needed and the result states `provider_class` `offline` and `sent` false.
- **FR-003**: `--provider mock:<script>` MUST select the in-process mock (authored replies plus an optional fault schedule); `--provider replay:<audit>` MUST select replay of a recorded session audit with transcript. Both MUST be labelled with `provider_class` `mock` or `replay` respectively, `is_mock` true, `live` false and `cost_usd` 0 in every result and manifest; neither is ever labelled `live`, `local` or `cloud`, and a mock is never labelled `replay` or the reverse.
- **FR-004**: The provider selection MUST be given per command (`--provider`) and never stored, so no stored state can change the provider of a later command; `provider select` checks and describes a selection without storing it.
- **FR-005**: No cassette format or recorded-exchange corpus is added; replay reads only a session audit file.
- **FR-006**: Consent MUST be recorded only by `consent record --scope <scope> --i-agree`; without the flag the command exits 2 and records nothing. Consent records MUST be stored in the song workspace (never in a CLI configuration file) and hold no credential.
- **FR-007**: Before a mock or replay provider is called, a consent record for its scope (`mock` or `replay`) MUST exist; otherwise the command exits 8 (`studio.consent.required`) before any reservation or call.
- **FR-008**: Before dispatch, the worst case of the request MUST be reserved against the named budget session (default label `studio`); a missing session exits 9 (`studio.budget.no_session`) and a reservation over a limit exits 9 (`studio.budget.exhausted`), in both cases with nothing sent.
- **FR-009**: Each provider command MUST call its provider at most once per invocation; a provider failure MUST end the command with exit 10 and an error code `studio.provider.<failure>`, report the terminal state (attempt state, delivery, provider calls) and never switch to another provider, fall back or resend.
- **FR-010**: A reply that is not a JSON object MUST be treated as a malformed reply (exit 10) and never used.
- **FR-011**: Selecting the `claude`/`cloud` or `local` classes MUST exit 7 with `studio.provider.unavailable_in_cli`; recording consent for those scopes MUST exit 7 as well.
- **FR-012**: `provider send --out FILE` MUST write a content-free manifest (labels, provider identity, file hash, request and response hashes, attempt id and state, delivery, provider calls, resend, switch and fallback fields, consent scope, budget session) for successful and failed runs alike once the provider was resolved.
- **FR-013**: `budget set` MUST open a new session with explicit limits (requests, input tokens, output tokens, cost); an existing label exits 7 and keeps its limits. `budget check` MUST report `admitted` or `refused` with exit 0 and reserve nothing. `budget show` MUST report limits, usage and attempts by state.
- **FR-014**: Every command MUST stay offline: zero outbound non-loopback connections on every provider-state case, as observed from outside the process. A provider-capable command is a catalogued command whose catalog record declares the side effect `provider`; the census runs every such command. The command library stays Qt-free and network-free.
- **FR-015**: `--dry-run` MUST run every check and send, reserve and write nothing.

### Key Entities

- **Provider selection**: class (`offline`, `mock`, `replay`; `local` and `cloud` listed but unavailable), the named file and its SHA-256, provider name, labels.
- **Consent record**: scope, flag `--i-agree`, actor `cli`, record time; stored in the song workspace.
- **Budget session**: label, limits, attempts with states (reserved, dispatched, completed, failed_unsent, failed_sent, uncertain, cancelled), usage.
- **Provider run manifest**: the content-free record of one `provider send` invocation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the state census, 100% of cases end with their documented exit code and 0 outbound non-loopback connections are observed across all cases.
- **SC-002**: 0 consent records exist after every attempt to record consent without `--i-agree`.
- **SC-003**: 100% of mock results carry `mock` and 100% of replay results carry `replay` (never the other label, never `live`), each at 0 USD.
- **SC-004**: For each of the four injected failures (timeout, refusal, malformed reply, uncertain delivery) the provider is called exactly once and 0 resends, switches or fallbacks occur.
- **SC-005**: A budget refusal exits 9 with 0 provider calls in 100% of cases.
- **SC-006**: The five named tests pass: core.r6_studio_provider_select, core.r6_studio_consent_flag, core.r6_studio_no_fallback, cli.r6_studio_provider, cli.r6_studio_provider_state_census.

## Assumptions

- Dependencies MG-662 (studio command core and exit-code table), MG-656 (fault-injection decorator), MG-651 and MG-652 are on main.
- Only mock and replay providers are callable from the CLI in this feature; a host-injected Claude or loopback Qwen provider is an optional extension outside the pass.
- The studio CLI's consent gate is stricter than the general consent policy (which exempts mocks): mock and replay calls also need a recorded consent for their scope, so scripts exercise the same gate a live provider will pass through.
- Mock and replay calls cost 0 USD; reservations use a token worst case (estimated input plus the request's maximum output) and a cost of 0.
- Evidence goes to `.autonomy/evidence/MG-685/`.
