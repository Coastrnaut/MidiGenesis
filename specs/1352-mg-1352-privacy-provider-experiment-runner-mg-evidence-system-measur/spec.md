# Feature Specification: Classify content refusals by the provider's stop reason (MG-1352)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1352-mg-1352-privacy-provider-experiment-runner-mg-evidence-system-measur`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1352 (CAP-0066; units R-IDEA-10308, R-IDEA-10975), experiment runner (mg_evidence), actor system,
capability measure, class privacy-provider-consent-spend, started under owner decisions 311 and 323. AC-1 "classify
content refusal by the API stop reason": only signalled refusals stop the song, others go to repair; test
`backlog.cap_0066.ac01_classify_content_refusal_api_stop_re` [fail: treating every non-200 as a content refusal]. The
review merged CAP-0066 into CAP-0084 (MG-1370, role orchestration: the song stops without repair on a refusal stop
reason) and kept this id; MG-1352 is the measuring side in the evidence tool, MG-1370 the acting side in the product.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which record is classified? → A: The paid-run client's wire log, one per song: each `result` line gives answered or
  not, the stop reason (bounded provider text), the failure kind and code, the HTTP status and whether it failed before
  sending; each `dispatch` line marks a request as sent, so a dispatch with no result is `uncertain`; a `refused` line
  (the cap stopped a request before its dispatch) is `not_sent`.
- Q: How is "cut at the output limit" recognised? → A: By the failure code `response.truncated` (the client's code for
  an answer that reached its output limit on an HTTP 200); an unreadable answer is the failure kind `malformed_response`.
- Q: What does `provider_failure` mean for client-side errors such as an invalid request? → A: "Failed at the provider,
  not by the model": every sent failure that is neither a content refusal nor an output problem, including invalid
  request, authentication, permission, not found and spend limit; the report also counts each failure kind inside it.
- Q: What is the refusal rate's denominator? → A: All songs classified, with the count of songs that never got an answer
  reported beside it so a reader can recompute the rate without them.
- Q: What are the exit codes? → A: 0 classified, 5 a request sent after a content refusal, 7 refused input (damaged,
  missing stop reasons, sealed path), 3 unreadable, 2 usage.

### Session 2026-12-23

- Q: How does User Story 2 order the song outcomes, and which 13 request kinds does SC-001 count? → A: The independent
  reader's repair (reader aa4d, requirements.md R06): US2 follows FR-004's priority order (refusal, then output problem,
  then provider failure, then uncertain, then completed) whatever the order of the requests; SC-001 lists its 13 kinds
  and the expected count per class.

## Background

Studies count how often the model refused to write a song. A refusal is the model's own signal: an answered request
whose stop reason says "refusal". If a study counted every failed request (a server error, a timeout, a rate limit, an
answer cut at the output limit) as a refusal, the refusal rate would be inflated by provider trouble and output
problems, and songs that should have gone to the repair route would be reported as refused.

The paid-run client records, for every request, whether it was answered, its stop reason and, for a failure, the
failure kind, code and HTTP status. Nothing reads those records to give a study the right classes. This feature adds a
read-only classification in the evidence tool.

**Who runs what**: paid runs are owner- or operator-run only; no agent runs one. This feature classifies recorded runs
(planted mock-made records in the tests) and never starts a run, a provider or a connection. It does not change how the
paid client or the product reacts to a refusal (that is MG-1370).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each request gets the right class (Priority: P1)

A researcher classifies a run's requests. A request is a content refusal only when the provider answered and its stop
reason is "refusal". A request cut at the output limit, or an answer that could not be read, is an output problem (the
repair route). A rate limit, overload, server error, timeout, network or account error is a provider failure, never a
refusal. A request stopped before sending (cap, pause, consent) is "not sent". Everything else answered is "answered".

**Why this priority**: AC-1.

**Independent Test**: a planted record with one request of each kind; every request lands in its class.

**Acceptance Scenarios**:

1. **Given** an answered request with stop reason "refusal", **When** classified, **Then** it is `content_refusal`.
2. **Given** failures with HTTP 500, 529, 429 and 401 and a timeout with no status, **When** classified, **Then** none is a
   content refusal: they are `provider_failure` (the planted fault "every non-200 is a content refusal" must not happen).
3. **Given** an answer cut at the output limit and an answer that could not be parsed, **When** classified, **Then** both
   are `output_problem`.
4. **Given** a request refused by the cap before sending, **When** classified, **Then** it is `not_sent`.
5. **Given** an answered request with stop reason "end_turn" or "tool_use", **When** classified, **Then** it is `answered`.

---

### User Story 2 - Each song gets the right outcome (Priority: P1)

The researcher asks what happened to each song (one run of the paid client is one song). A song whose record holds a
content refusal is `stopped_by_refusal`; otherwise one with an output problem is `repair_route`; otherwise one with a
provider failure is `provider_failure`; otherwise one with an uncertain request is `uncertain`; otherwise `completed`
(FR-004's priority order, whatever the order of the requests in the record). The record must
also show that a refusal really stopped the song: a request sent after a content refusal makes the classification fail.

**Why this priority**: "only signalled refusals stop the song, others go to repair".

**Independent Test**: planted songs for each outcome, and one where a request follows a refusal.

**Acceptance Scenarios**:

1. **Given** a song with a content refusal as its last request, **When** classified, **Then** it is `stopped_by_refusal`.
2. **Given** a song with an answer cut at the output limit and later answered requests, **When** classified, **Then** it
   is `repair_route`, not refused.
3. **Given** a song ending on an HTTP 529, **When** classified, **Then** it is `provider_failure`, not refused.
4. **Given** a song where a request was dispatched after a content refusal, **When** classified, **Then** the command
   fails (`evidence.refusal.sent_after_refusal`) naming the position.
5. **Given** several songs, **When** classified together, **Then** the report gives the count of each song outcome and
   each request class, and the refusal rate as refused songs over songs.

### Edge Cases

- A failure that carries failure kind "refusal" (a refusal reported as a failed request, as the tool loop does) is a
  content refusal only when its stop reason is "refusal"; a refusal kind with any other stop reason is an output
  problem (the record is not consistent and the report notes it).
- An unknown stop reason on an answered request is an output problem (the client also stops on it); the report lists
  the unknown value as a bounded code, never the answer text.
- Every result line carries a stop reason field, empty when the provider gave none (normal on a failed request). An
  empty value on a failed request is not "unknown"; an answered request with an empty stop reason is an output
  problem (note `empty_stop_reason`). Only a missing field takes the old route.
- A request with no result line (the run ended while it was in flight) is `uncertain`, its own class, never a refusal.
- A record without stop reasons (older records) takes the old route: refused with a code that says what is missing.
- A damaged line or a file without a final line break: refused. A wire log carries no song id, so each file named is
  taken as one song; the operator names one file per song.
- Mock records are labelled as declared by the operator and never counted as a real model's evidence.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence tool MUST offer a read-only classification of a paid-run record (one or more songs, one record
  each) into request classes `content_refusal`, `output_problem`, `provider_failure`, `not_sent`, `uncertain` and
  `answered`.
- **FR-002**: A request MUST be `content_refusal` only when its recorded stop reason is a refusal signal: "refusal"
  (the Claude route) or "content_filter" (the OpenAI-compatible local route); no HTTP status, failure kind or code alone
  may make it one.
- **FR-003**: A request cut at the output limit (failure code `response.truncated`, or an answer whose stop reason is
  "max_tokens", "length" or "model_context_window_exceeded"), an unreadable answer or an unknown stop reason MUST be
  `output_problem`; a rate limit, overload, server error, timeout, network, account, permission, not-found, spend-limit
  or invalid-request failure that was sent MUST be `provider_failure`; a request failed before sending MUST be
  `not_sent`.
- **FR-004**: Each song MUST get one outcome: `stopped_by_refusal` (any content refusal), else `repair_route` (any output
  problem), else `provider_failure` (any provider failure), else `uncertain` (any uncertain request), else `completed`.
- **FR-005**: The classification MUST fail (exit 5, `evidence.refusal.sent_after_refusal`) when a request was dispatched
  after a content refusal in the same song.
- **FR-006**: The report MUST give counts per request class and per song outcome and the refusal rate; it MUST hold
  codes, counts and positions only: no prompt, response text, failure message, request id, key label, account or absolute path.
- **FR-007**: The command MUST read only the files named, write nothing but its report, start no program, read no
  credential or environment variable and open no connection.
- **FR-008**: Records lacking stop reasons MUST take the old route (refused, naming the missing field); nothing is
  guessed.
- **FR-009**: Tests MUST use planted records only, with zero outbound connections; mock records never count as a real
  model's evidence.

### Key Entities

- **Request record**: answered or not, stop reason, failure kind, failure code, HTTP status, sent or not.
- **Request class**: one of the six classes of FR-001.
- **Song outcome**: one of the five outcomes of FR-004.
- **Classification report**: counts per class and outcome, refusal rate, per-song outcome list, notes, mock label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted record with one request of each kind (13 kinds: answered with stop reason `end_turn`, answered
  with `tool_use`, stop reason `refusal`, the local route's `content_filter`, HTTP 500, 529, 429 and 401, a timeout with
  no status, an answer cut at the output limit, an answer that could not be parsed, an unknown stop reason, and a
  request refused by the cap before sending), 13 of 13 land in the expected class (2 `content_refusal`, 5
  `provider_failure`, 3 `output_problem`, 1 `not_sent`, 2 `answered`), and 0 failed requests are counted as content
  refusals.
- **SC-002**: On 5 planted songs (one per outcome) the outcomes are 5 of 5 right and the refusal rate is exactly 1/5.
- **SC-003**: A planted song with a request after a refusal fails and names the position.
- **SC-004**: Tests make 0 outbound connections and start 0 provider processes.

## Traceability

- AC-1 → User Stories 1 and 2, FR-001..FR-005, SC-001..SC-003; fail case "every non-200 a content refusal" → scenario
  1.2 and SC-001. Privacy, offline, old route → FR-006..FR-009, SC-004.

## Assumptions

- One paid-client wire log is one song (the client runs one song per run); a lane's songs are given as several files.
- The repair route itself (the turn that asks the model to fix an output problem) and the song stop in the product are
  owned elsewhere (the paid client's existing repair turns; MG-1370). This feature only classifies records.
- Sibling MG-1351 reads the same wire logs for its outage rule; this feature uses its own classes and names.
