# Feature Specification: Factory song record v2 (mg.factory.song/2)

**Feature Branch**: `feat/mg-3689-song-record-v2`

**Created**: 2026-12-17

**Status**: Draft

**Input**: MG-3689 (R10, Codex eng-r10-assessment RR-15, research check 6; lead allocation under decision 231). Ledger
acceptance: "mg.factory.song/2 records the served model reported by the route (not only the requested one), route none
and the conformance purpose, and the edit trace digest from the post-step; /1 records still read unchanged; a /2 record
missing the served model is refused for study arms; MG-3686 references it by hash; planted tests with the fake claude and
mock routes". Lead additions from the Codex handoff check: the served model as the route reports it; route none and
purpose conformance; the MG-3649 edit-trace digest from the post-step with an explicit "trace pending" state; the binary
sha256 plus a gated/ungated flag, and the protocol hash; hand edits and overrides refused or flagged; /1 records read
unchanged; a /2 record with no served model refused for study arms; the MG-3690 order fields carried over.

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (reversible lead decision).

- Q: What exit codes does `factory record event --attempt` use? → A: 2 for usage errors (with `--data`, another kind, a
  version 1 record), 5 for every refusal code, 3 for an unreadable file; the same scheme as the other record commands.
- Q: How must the reply named by an imported attempt be tied to the song folder? → A: at least one `--file` must be
  named and one of the named files must hash to the attempt's reply_sha256; otherwise `factory.record_attempt_mismatch`.
- Q: Is a gated flag of true taken on trust? → A: no; `build.gated` true needs `build.gate_ref` (non-empty text naming
  the gate record); false needs nothing more. The record states the claim and its reference, it does not verify gates.
- Q: Which pending trace does a later trace step event resolve? → A: the trace state of the latest chart event before
  it; a chart event after the trace step starts a new state. The study check reads only the latest chart event's state.
- Q: Does a mock route's reported model count as a served model? → A: yes, it is recorded as reported; a mock record is
  refused for study by the existing purpose and mock rule, so no mock model can enter a study sample.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A study song names the model that really answered (Priority: P1)

A researcher runs a factory batch and keeps each song in a song folder with its record (MG-3659). Today the record names
only the model that was asked for. A route may answer with another model (a swap the route reports), so a study song
could be counted under the wrong model. With a version 2 record, the result of each send names the model the route
reported as serving it, and the study check refuses a version 2 record whose successful reply has no served model.

**Why this priority**: a study sample attributed to the wrong model is a wrong scientific claim; this is the core of the
acceptance.

**Independent Test**: run one planted route that reports a served model different from the requested one, import its
attempt record into a version 2 song record, and check that the result event names both; run a planted route that
reports no served model and check that the study check refuses the record.

**Acceptance Scenarios**:

1. **Given** a version 2 song record and a runner attempt record whose route reported model B while model A was
   requested, **When** the result is recorded from that attempt record, **Then** the result event holds served model B,
   the route that reported it, and the requested model A stays in the header.
2. **Given** a version 2 study record whose ok result names no served model, **When** the study check runs, **Then** it
   reports `factory.record_no_served_model` and exits 5.
3. **Given** a version 2 record with purpose smoke and no served model, **When** the plain check runs, **Then** it passes
   (the rule applies to study only).
4. **Given** an attempt record that is a mock while the song record says it is not a mock (or the cell, reply hash or
   order differs), **When** the result is imported, **Then** it is refused with `factory.record_attempt_mismatch` and
   nothing is appended.

---

### User Story 2 - Records name the exact build, its gate status and the protocol (Priority: P1)

A reviewer must know which binary made a song, whether that binary came from a passed gate, and which protocol it ran
under. A version 2 header names the build's binary sha256, a gated flag (true or false) and the protocol hash (or an
explicit null when no protocol applies). The study check refuses a version 2 record with no protocol hash.

**Why this priority**: provenance of the build and protocol is required before any record is cited (MG-3686 refers to
records by hash).

**Independent Test**: write version 2 headers with and without each field and check acceptance and refusal codes.

**Acceptance Scenarios**:

1. **Given** a version 2 header without `build.binary_sha256` or `build.gated`, **When** it is written, **Then** it is
   refused with `factory.record_schema` and no file is written.
2. **Given** a version 2 study record with a null protocol hash, **When** the study check runs, **Then** it reports
   `factory.record_no_protocol`.

---

### User Story 3 - Conformance and no-send records are honest (Priority: P2)

The parity re-judge and other conformance checks make song records that never send anything. Today they must pretend to
use the API route with the model "none". A version 2 record may say route `none` and purpose `conformance`. A send event
in a route none record is refused, and a study record can never use route none.

**Independent Test**: write a route none conformance header with no route block, append a step event (accepted) and a
send event (refused with `factory.record_route_none`).

**Acceptance Scenarios**:

1. **Given** a version 2 header with route none and a `cli` or `api` block, **Then** it is refused (a route none record
   names no route details).
2. **Given** a version 2 header with purpose study and route none, **Then** it is refused.
3. **Given** a route none record, **When** a send event is appended, **Then** it is refused with
   `factory.record_route_none`; the check reports the same code for such an event found in the log.

---

### User Story 4 - The post-step records the edit trace or says it is pending (Priority: P2)

The post-step writes the song's chart from a reply (first), a join, a repair, a hand edit or a rebuild. For a version 2
record, the chart event carries the edit trace (MG-3649, `mg.edit.trace/1`) digest when one is given, an explicit
`pending` state when the chart came from an edit whose trace is not yet given, or `none` for a first reply used as it
came. A later `trace` step event records the digest and resolves the pending state. The study check refuses a record
whose trace is still pending.

**Independent Test**: post a first reply (trace none), post a repair with no trace (pending; study check refuses), post
a repair with a trace file (recorded with its sha256).

**Acceptance Scenarios**:

1. **Given** a version 2 record and a post of kind first, **Then** the chart event holds trace state `none`.
2. **Given** a post of kind repair without a trace file, **Then** the chart event holds trace state `pending` and the
   study check reports `factory.record_trace_pending`.
3. **Given** a post with a trace file whose schema is `mg.edit.trace/1`, **Then** the chart event holds trace state
   `recorded` and the file's sha256; a trace file of another schema is refused with `factory.post_trace` and nothing is
   written.
4. **Given** a version 1 record, **When** the post-step runs, **Then** its events are exactly as before (no trace field).

---

### User Story 5 - Hand edits and overrides are refused for study and flagged otherwise (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a version 2 record with purpose study, **When** a `hand_edit` or `override` event is appended, **Then** it
   is refused with `factory.record_study_edit` and nothing is appended.
2. **Given** a version 2 record with any other purpose, **When** such an event is appended, **Then** it is accepted and
   check and show print `flag <kind>: event <n>` lines; the exit code is unchanged by flags.
3. **Given** a version 2 study record whose log holds such an event (written by hand), **When** the check runs, **Then**
   it reports `factory.record_study_edit`.

---

### User Story 6 - Interleaved runs carry their order; version 1 records are unchanged (Priority: P3)

**Acceptance Scenarios**:

1. **Given** a version 2 header with `order {seed, position, order_sha256}`, **Then** it is validated (seed a whole
   number, position from 1, order_sha256 a sha256); an imported attempt whose order stamp differs is refused.
2. **Given** an attempt with an order stamp and a header without one, **When** imported, **Then** the result event
   carries the order stamp.
3. **Given** any existing version 1 record and fixture, **When** it is written, checked or shown, **Then** the result is
   byte-identical to before; version 1 headers still refuse purpose conformance and route none.

### Edge Cases

- An attempt record that is not `mg.factory.attempt/1`, or whose state is not replied or held with a reply hash: refused
  with `factory.record_attempt` (non-ok results are still recorded with `--data`).
- `--attempt` together with `--data`, or with a kind other than result: usage error (exit 2).
- A served model reported as an empty string counts as not reported.
- A version 2 record with no result yet (planned or uncertain) is not refused for a missing served model; the check
  refuses only an ok result with no served model.
- A `trace` step event in a version 2 record must name a sha256 of the trace; it resolves the latest pending chart.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record accepts schema `mg.factory.song/2` beside `mg.factory.song/1`. Version 1 validation, events,
  check and show are unchanged.
- **FR-002**: A version 2 header requires everything version 1 requires plus `build.binary_sha256` (sha256),
  `build.gated` (true or false; true also needs `build.gate_ref` text) and `protocol_sha256` (sha256 or null). Purpose may also be `conformance`. Route may also
  be `none`; route none needs no `cli` or `api` block and refuses one; purpose study refuses route none.
- **FR-003**: A version 2 header may hold `order {seed, position, order_sha256}` (the MG-3690 stamp), validated as in
  User Story 6.
- **FR-004**: In a version 2 record an ok result may carry `served_model` (non-empty text) and `served_by` (the route
  name that reported it); `served_by` is required whenever `served_model` is present and absent otherwise, and an empty
  `served_model` is a schema error (a route that reports nothing leaves both out). The study check refuses an ok result with no served model (`factory.record_no_served_model`).
- **FR-005**: `factory record event DIR --kind result --attempt FILE [--file REL]...` builds the result data from a
  runner attempt record (`mg.factory.attempt/1`): outcome ok, reply_sha256, served_model and served_by when reported,
  `requested_model` copied from the header's arm model, the attempt record's sha256 and its order stamp. The import
  only reads the attempt record; it never calls a route. It refuses (exit 5, nothing appended) a schema or
  state that is not a reply (`factory.record_attempt`), and a mock flag, cell, order or reply hash that disagrees with the
  song record or its named files (`factory.record_attempt_mismatch`); one named file must hash to the reply. It needs a
  version 2 record. Exit codes: 2 usage, 3 unreadable file, 5 refusal.
- **FR-006**: A send event in a route none record is refused at append and reported by check (`factory.record_route_none`).
- **FR-007**: For a version 2 record the post-step's chart event (step chart, join, repair, hand edit or rebuild) holds
  `trace {state none|pending|recorded, sha256?}`: none for a first reply with no trace file, recorded with the file's
  sha256 when a trace file of schema `mg.edit.trace/1` is given, pending otherwise. A trace file of another schema is
  refused (`factory.post_trace`) before anything is written. For a version 1 record the post-step's events stay exactly as
  before; a trace file is still schema-checked but nothing about it is recorded. A later step event named trace with `output_sha256`
  resolves the latest chart event before it. The study check refuses a record whose latest chart trace is pending
  (`factory.record_trace_pending`).
- **FR-008**: In a version 2 study record, hand_edit and override events are refused at append and reported by check
  (`factory.record_study_edit`). In other version 2 records they are accepted and listed as flags by check and show.
- **FR-009**: The study check of a version 2 record refuses a null protocol hash (`factory.record_no_protocol`). The
  existing purpose and mock rule still applies.
- **FR-010**: The record's header sha256 and chain head stay the identifiers other records (MG-3686) cite; check prints
  the head as before.
- **FR-011**: Nothing new is sent or downloaded; no secret is written (the secret rule applies to version 2 fields).

### Key Entities

- **Song record v2**: the header of a song folder: version 1 fields plus binary sha256, gated flag, protocol hash,
  optional order stamp; purpose conformance and route none allowed.
- **Result event (v2)**: the version 1 result data plus served model, served by, requested model, attempt record sha256
  and order stamp.
- **Trace state**: none, pending or recorded (with the edit trace's sha256), on the post-step's chart event.
- **Flag**: a hand edit or override in a non-study version 2 record, listed by check and show.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In planted runs (a mock route and the fake claude with a model swap), 100% of imported results name the
  model the route reported; a route that reports none yields a study refusal in 100% of cases.
- **SC-002**: Every existing version 1 test and fixture passes unchanged (0 changed expectations).
- **SC-003**: Each refusal code in FR-002..FR-009 is exercised by at least one planted test case.
- **SC-004**: A study check passes only for a version 2 record with a served model on every ok result, a protocol hash,
  no pending trace, no hand edit or override, purpose study and mock false.

## Assumptions

- Song records are written by drivers through `factory record` and by the post-step; the runner keeps its own attempt
  records (MG-3656), so the bridge is the import of an attempt record into a result event, not a change to the runner.
- The parity re-judge keeps writing version 1 records in this feature; moving it to route none is a later change.
- MG-3686 (provenance record) cites song records by their header sha256 and chain head; this feature only keeps those
  stable and documented.
- Dev and synthetic fixtures only; no private charts.
