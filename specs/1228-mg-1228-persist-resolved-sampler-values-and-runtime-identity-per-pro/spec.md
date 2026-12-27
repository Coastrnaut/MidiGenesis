# Feature Specification: Persist resolved sampler values and runtime identity per provider call

**Feature Branch**: `1228-mg-1228-persist-resolved-sampler-values-and-runtime-identity-per-pro` (spec directory; work happens
on the group branch `feat/mg-1227-1254-provider-audit`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger MG-1228 (owner 2026-12-11 22:07 EST via PM, "Allocate as backlog now (Recommended)"; started in group
G-D on 2026-12-12): "Per provider call, persist the resolved sampler values actually sent (temperature, top_p, top_k,
max tokens, or not_sent) and the local runtime identity (weights sha256 or server-reported hash, runtime name and
version, else unavailable)." Source group PG-04 (AI audit). Nearest: MG-1155 (capability fingerprint), MG-657, MG-677.

## Context

A provider call's musical result depends on the sampler values the request carried and on the exact model runtime that
answered. Today the audit row (MG-490) records provider, model and hashes, but not the sampler values, and nothing
records which local weights and runtime build answered. When the person changes a default (for example the local
temperature) the old calls can no longer be explained: reading the current settings would report the new value. This
feature writes one call identity record per provider call, before the call is sent, holding the values that call
actually used.

## Clarifications

### Session 2026-12-12

Resolved autonomously with reversible documented defaults (owner standing rule: work autonomously; no questions held).

- Q: Which sampler fields are recorded? → A: temperature, top_p, top_k, seed and max tokens. Each is either
  `requested` with the value sent, or `provider_default` (the request did not carry it, so the provider's own default
  applied); never omitted.
- Q: Which runtime fields are recorded? → A: weights sha256, runtime name and runtime version. Each is either `known`
  with its value or `unavailable` with a reason (for example "cloud provider: weights and runtime are not reported").
  A weights hash comes from the weights file the person names (its SHA-256 computed locally) or from a hash the server
  reports; the record names which (`file` | `server`).
- Q: Where is the record stored? → A: In an append-only call identity log (one JSON line per call, durable append,
  schema `mg.provider_call_identity/1`) kept beside the budget journal, not in the workspace database: no workspace
  schema change (lead decision, reversible: avoids colliding schema versions across parallel work).
- Q: What if the record cannot be written? → A: The call is not sent; the caller receives a failure
  (`identity.write_failed`) and nothing reaches the provider.
- Q: The ledger names a dispatch-mock fixture "AM-1155-DISPATCH" from drafts-007, which is not in the repository. → A:
  An in-repository recording spy provider with the same role (counts sends, records the order of write and send)
  stands in (lead decision; noted for the reviewer).
- Q: Does the record keep the weights file's path? → A: No. Only the hash and its source (`file` | `server`) are
  stored; a path can be personal (privacy rule: no personal paths in records).
- Q: How are numbers stored? → A: As the exact value sent (JSON number, shortest round-trip form), so a stored 0.7
  reads back as 0.7.

### Session 2026-12-23

Independent reader's repair (reader acc0, 2026-12-23), recorded as the answer of this autonomous run.

- Q: What acceptance scenarios do User Stories 3 and 4 test? → A: US3: Given a cloud-style mock, When a call is
  recorded, Then each runtime field is unavailable with a non-empty reason. US4: Given a writer that fails, When the
  call is made, Then identity.write_failed is returned and 0 sends happen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Explain an old call after the defaults changed (Priority: P1)

A musician runs a role task with the local model at temperature 0.7, then changes the default to 0.3 and runs again.
Reading the first call's record still shows 0.7 and the runtime version of that time; the second shows 0.3.

**Why this priority**: This is the audit value of the feature (AC-1).

**Independent Test**: Two runs through the recording spy with different settings; read both records back after the
second run; each record holds its own values.

**Acceptance Scenarios**:

1. **Given** run 1 at temperature 0.7 and runtime version 1.0, **When** the defaults change to 0.3 and version 1.1 and
   run 2 completes, **Then** reading run 1's record gives 0.7 and 1.0 and run 2's gives 0.3 and 1.1.

---

### User Story 2 - Each field is its own fact (Priority: P1)

**Independent Test**: Seven variants, each changing exactly one of temperature, top_p, top_k, seed, weights sha256,
runtime name, runtime version against a base; in each, exactly that field differs from the base record. The weights
sha256 equals the test's own SHA-256 of the planted weights file (AC-2).

**Acceptance Scenarios**:

1. **Given** a base call and a variant changing one field, **When** both records are compared, **Then** only that field
   differs.

---

### User Story 3 - Unavailable is said, not hidden (Priority: P2)

**Independent Test**: A cloud-style mock (no runtime identity): every runtime field is `unavailable` with a non-empty
reason; no field is missing or empty (AC-3).

**Acceptance Scenarios**:

1. **Given** a cloud-style mock, **When** a call is recorded, **Then** each runtime field is unavailable with a
   non-empty reason.

---

### User Story 4 - Written before sending, nothing secret (Priority: P1)

**Independent Test**: The spy checks that the record exists before its send is called; the record holds no prompt
text, system text or credential; the spy counts 0 real sends (it is a mock); a failing writer means 0 sends (AC-4).

**Acceptance Scenarios**:

1. **Given** a writer that fails, **When** the call is made, **Then** identity.write_failed is returned and 0 sends
   happen.

### Edge Cases

- The route's adapter refuses after the record is written (offline, policy): the record stays; it states the values
  the call would have carried, and the audit row (MG-490) says the call was refused. Records are never deleted.
- A planted weights file that cannot be read: weights sha256 is `unavailable` with the read error as reason; the call
  still goes ahead (identity is recorded, not required).
- A tool loop with several calls: one record per call, numbered in order.
- A record line torn by a crash: earlier records stay readable; the torn line is reported when reading.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every provider call that is about to be sent, the system MUST write one call identity record before
  the send. In the product this is done in the shared provider chain, directly around the adapter, so every attempt of
  every studio entry point is recorded and a request refused by an outer layer is not.
- **FR-002**: The record MUST hold temperature, top_p, top_k, seed and max tokens, each `requested` with the value sent
  or `provider_default`; no field may be omitted or empty.
- **FR-003**: The record MUST hold weights sha256, runtime name and runtime version, each `known` with a value (the
  weights hash also naming its source `file` or `server`) or `unavailable` with a non-empty reason. A server-reported
  weights hash is accepted only as 64 hexadecimal characters (stored lower case); anything else is `unavailable` with
  the reason "server hash is not a SHA-256".
- **FR-004**: Values MUST be taken from the request and settings at send time; reading a record MUST NOT consult the
  current settings.
- **FR-005**: The record MUST NOT contain prompt, system or tool text, or any credential; it holds the call number,
  provider kind, model, the fields above and the schema id. The provider's name is not stored: it contains the server
  address, and a person may type a user name and password into an address. The check that refuses such an address runs
  after the record is written, so the record must be safe without it (review finding, 2026-12-12).
- **FR-006**: If the record cannot be written, the call MUST NOT be sent and the caller MUST get the failure
  `identity.write_failed`. Its message names the log file (not its folder, because failure messages are also kept in the
  audit records) and says what to do.
- **FR-013**: When a log already holds the largest call number (2^63 - 1, only possible in a damaged or edited file), the
  next call MUST be refused with the same failure instead of getting a negative number.
- **FR-014**: A provider's name, which audit records and messages show, MUST NOT contain a user name or password typed
  into the address.
- **FR-007**: The log MUST be append-only (one JSON line per record) and readable back in order. Reading MUST return
  every good record together with the list of damaged or torn lines (line number and reason); a damaged line MUST never
  hide the good ones, be dropped silently or be overwritten.
- **FR-011**: The log MUST be safe for several threads and for several programs using the same file: whole lines, no call
  number given out twice.
- **FR-012**: Call numbers MUST continue from an existing log instead of starting at 1 again, and MUST skip the number a
  damaged line may have held.
- **FR-008**: A weights hash from a file MUST equal the SHA-256 of the file's bytes.
- **FR-009**: The core part stays free of Qt and network code; tests use mock providers only.

- **FR-010**: The record MUST NOT contain the weights file path or any other file path.

### Key Entities

- **Call identity record** (`mg.provider_call_identity/1`): call number, provider kind, model, five
  sampler fields, three runtime fields.
- **Sampler field**: state `requested` (value) | `provider_default`.
- **Runtime field**: state `known` (value, and for weights the source) | `unavailable` (reason).
- **Call identity log**: append-only JSON-lines file of records.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a defaults change, 100% of earlier records read back with their own values (AC-1).
- **SC-002**: In 7 of 7 single-field variants exactly one field differs, and the weights hash equals the planted file's
  SHA-256 (AC-2).
- **SC-003**: With a cloud-style mock, 3 of 3 runtime fields are `unavailable` with a reason; 0 fields are missing or
  empty (AC-3).
- **SC-004**: Every record is written before its send; 0 records contain prompt text or a credential; a failing writer
  yields 0 sends; the spy counts 0 real sends (AC-4).

## Assumptions

- Today's local compatible route sends temperature and top_p from its settings and never top_k or seed; the Claude
  route sends none of the four (provider defaults); max tokens is always sent.
- The runtime identity of a local server is supplied by the caller (weights file the person names, or a hash the server
  reports, and the runtime's name and version); MidiGenesis never downloads or probes anything to find it.
- The studio window gives its shared provider factory one log, `provider-calls.jsonl`, beside the library database.
- No studio route knows its server's weights hash, runtime name or version, so a local call records them as
  `unavailable` with the reason; a setting where the person names them is a follow-up.
- The command-line `studio` commands use only mock and replay providers and send nothing, so they write no record. The
  experiment tools under tests/tools build their own provider factory and are not covered; they are not product routes.
