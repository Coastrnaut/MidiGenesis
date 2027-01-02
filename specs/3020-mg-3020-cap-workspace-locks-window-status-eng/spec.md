# Feature Specification: Attempted, accepted or never attempted, per window, with its response (MG-3020)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3020: "New capability workspace-locks: window-status. Each window shown attempted, accepted or never attempted with source response; planted run where it does not hold (test must reject)." The ledger states this sentence five times (AC-1 to AC-5, source rows CX016-0237, CX016-0323, CX016-0334, CX017-0035 and CX017-0037); it is one capability here, and FR-001 to FR-006 cover all five.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Where is "never attempted" decided from? → A: From the window's own record: no attempt reached the transport (no request record of the window, and no attempt with an answer, a tool call or a failure on the wire). It is not inferred from a missing answer (FR-002).
- Q: How is the not-sent reason named? → A: One of `time_stop` (the window is in the run's time-stop remaining list), `budget`, `cancel`, `halt` (a stop of the run itself, of the song, or a turn that never came) or `before_sending` otherwise (FR-004).
- Q: Which response does an accepted window name when it needed repairs? → A: The response whose answer passed the checks and was merged, which is its last attempt (FR-003).
- Q: How is a window matched to its request records? → A: By the window key the request records already carry; the last record of that window in send order is the last response (FR-003).
- Q: Does the summary need a new schema version? → A: No. The added counts are new properties of mg.fullsong_summary/1 rows; older readers ignore them and old rows have none (FR-005, FR-006).

### Session 2026-12-31 (research's finding RAA, checked against today's code)

- Q: A request was sent, and a later one of the same attempt is refused by the budget: what is the window? → A: Attempted, with
  the response of the request that was sent. Any sent request makes a window attempted (FR-002).
- Q: Which stops read as `halt`? → A: Every stop of the run itself (codes `real.*` and `budget.*`), a song that stopped because
  the AI service declined a request, and a window whose turn never came. `budget` is the shared budget of the compose (FR-004).
- Q: A run ended with an error and lists no window: what does the summary say? → A: Not recorded, never 0/0/0 (FR-005).
- Q: The AI service declines a part and the song stops: what are the parts whose turn never came? → A: Parts of the AI service
  that were never attempted (`halt`), not parts of the offline engine (FR-002; test `backlog.mg_3020.ac01_declined_song_names_every_part`).
- Q: Does an offline run name its source? → A: Yes, for every window whose turn came (FR-003).

### Session 2026-12-31, second part (research ruling 454: what "shown" means)

- Q: Is the run record of the test tool the place where the states are shown? → A: No. A person must see them in the product: in
  the answer of `midigenesis_ws compose` and of the song tool, from the same function as the record (FR-007, FR-008).
- Q: What can the source be there? → A: Only the offline engine: both compose without a provider. Request id and answer hash are
  proven with a planted provider in the library test and in no product path. Any later product path that composes a full song with
  a provider shows the same list.
- Q: Does the studio's Compose with Claude have such windows? → A: No. It asks for a plan and then lets roles write; it never runs
  the full-song workflow, which only the command and the song tool run (checked on 2026-12-31).
- Q: What is a window of the offline engine whose turn never came? → A: Never attempted, with the reason, as any other (FR-002).
- Q: And one for bars in which its track has nothing to play? → A: It stays in the list, marked `nothing_planned`; the text counts
  it apart and gives it no line. No stop makes it missing (MG-3028 FR-003).
- Q: The answers of the command and the tool have no request log. Can a sent request read as not sent there? → A: It must not. The compose
  counts for each attempt how many requests left. When even that isn't known, the state is unknown, and the text says so (FR-001, FR-002).
- Q: The class of a window that was sent and then stopped was `not_sent`. → A: It is now `stopped_after_sending`: the state and the
  class of one window may not contradict each other (FR-006).
- Q: Who reads the class, and does the new value change what is booked or sent again? → A: Checked by reading on 2026-12-31. Three places
  read it: the timeline of a run (MG-3034), which shows both values as "stopped"; the run tool, for the count of windows that ended (only
  the class "paused" matters there) and as the error of a window without a code; and the records themselves. The batch summary reads the
  status and the attempt state. Resume, cost and the song factory don't read it: resume goes by the run's request log, where a request
  without a stored answer is never sent again by itself, and the shared budget keeps the whole reservation of a request whose usage wasn't
  reported. The `not_sent` of the cost journal, of the factory, of the chart repair and of `studio provider` are values of their own.

### Session 2026-12-31, third part (what the second reading found)

- Q: Claude Code runs and then the answer is refused (its turn or dollar limit, another model, an API key, a start that isn't isolated).
  Was the request sent? → A: Yes. The run tool took these for refusals before sending: such a request was missing from its log and its usage,
  its window could read never attempted, and a restart sent it again. It now counts as sent, is written with its usage or with "not
  reported", and is never sent again by itself (FR-002, FR-009).
- Q: Is a list of such codes kept? → A: No. `cli.api_key_source` comes before the start as well as after it, so the fact that the program ran decides.
  The run tool's checkpoint now records it with every failed request. Only for the lines of older programs, which don't, does the code decide:
  those known to come before the start count as not sent, and every other one of Claude Code, a new one too, counts as may have been sent
  and isn't sent again (contracts/claude-code-endings.md, with every place that starts Claude Code and every code).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know which windows were tried and what came back (Priority: P1)

A song made by an assistant is composed in windows (one track over a few bars). After a run, the person reading its records
sees for every window one of three states: accepted (its answer is in the song), attempted (a request went out and the answer
was refused or failed) or never attempted (nothing was sent: the budget, the time limit, a cancel or a halt stopped it
first). For every window that was attempted or accepted, the record names the response it came from: the request, a hash of
the answer text, why the answer stopped, and the failure code if any.

**Why this priority**: It is the whole acceptance (AC-1 to AC-5).

**Independent Test**: A planted run with four windows: one accepted on its first answer, one attempted twice and refused, one
whose request failed at the provider, and one never sent because the budget ran out. The records show accepted, attempted,
attempted and never attempted, and the first three name their last response; a planted record that shows the unsent window
as attempted, or an accepted window without its response, is rejected.

**Acceptance Scenarios**:

1. **Given** a window whose answer was merged, **When** the records are written, **Then** it is "accepted" with the response its notes came from.
2. **Given** a window that sent at least one request and was not merged, **When** the records are written, **Then** it is "attempted" with its last response (request id, text hash, stop reason, failure code) and the number of attempts.
3. **Given** a window for which nothing was sent (budget, time stop, cancel, halt, or a failure before sending), **When** the records are written, **Then** it is "never attempted", with the reason it was not sent and no response.
4. **Given** a window composed by the offline engine, **When** the records are written, **Then** it is "accepted" with the source "offline engine" and no provider response.
5. **Given** a window of which neither a log nor a count tells whether a request left, **When** the list is made, **Then** it is "unknown", with neither a reason nor a source, and the text says that it isn't recorded.
6. **Given** a compose with the command that its time limit stopped, **When** the person reads the answer, **Then** it gives the three counts and one line with the reason for each window that isn't accepted, and `--json` holds the same list.
7. **Given** the same with the song tool, **When** its answer is read, **Then** it holds the same list as the command's.
8. **Given** a run on Claude Code whose answer was refused because another model gave it, **When** the run is started again with its checkpoint, **Then** that request isn't sent again, and the first run's records name it, its failure code and its usage or "not reported".

---

### User Story 2 - Count them across a batch (Priority: P2)

The batch summary of a run says how many windows of each cell were accepted, attempted and never attempted, so a reader can
tell a song that was cut short from one whose answers were refused.

**Why this priority**: The summary is where several runs are compared.

**Independent Test**: A batch of two planted cells; the summary gives the three counts per cell and their sum equals the
number of windows.

**Acceptance Scenarios**:

1. **Given** a batch of cells written with this feature, **When** the summary is made, **Then** each cell gives the three counts and they sum to its window count.
2. **Given** a cell whose records were written before this feature, **When** the summary is made, **Then** the cell keeps its complete and missing counts as before and its three new counts are shown as not recorded.

### Edge Cases

- A window attempted, then stopped by the time limit before its repair was sent: "attempted" (one request went out); its response is the one that came back.
- A request dispatched by an earlier process and left uncertain: "attempted" with failure code real.uncertain; never "never attempted".
- A window with an answer but a lost response record: "attempted" with the response named "not recorded"; never invented.
- A window in conflict with an earlier window: "attempted" (its answer arrived), class conflict as before.
- Writing the records contacts no provider.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1..AC-5): Every window of a run's records MUST have exactly one attempt state: accepted, attempted or never_attempted. Only where neither a request log nor the count of the attempt can tell whether a request left, the state is unknown. The records of a run have the log, and the log holds every request that was sent, also one whose answer was refused.
- **FR-002** (AC-1..AC-5): A window is never_attempted only when no request of it reached the transport, whatever refused a later one; it is accepted only when its result was merged; otherwise attempted. A sent request MUST never read as not sent, in the state, the class or the text; what isn't known reads as unknown, with neither a reason nor a source. A request given to Claude Code counts as sent from the moment the program runs, also when its answer is refused afterwards.
- **FR-003** (AC-1..AC-5): An accepted or attempted provider window MUST name its source response: the request id, the SHA-256 of the answer text, the stop reason and the failure code (empty when none), taken from the run's own request records matched by window key; for an accepted window the response whose answer was merged, for an attempted one the last response. When the request record is missing, the response is "not recorded". A window composed by the offline engine names the source "offline engine" and no provider response; it is accepted when merged, never_attempted when the run ended before its turn, and attempted otherwise.
- **FR-004**: A never_attempted window MUST give the reason it was not sent (`time_stop`, `budget`, `cancel`, `halt` or `before_sending`, the first that fits in that order) and no response.
- **FR-005**: The batch summary MUST give per cell the count of each attempt state; for records without attempt states, or of a run that ended with an error and lists no window, it MUST keep the old counts and show the new ones as not recorded.
- **FR-006**: Every existing field of the window outcomes and the summary MUST keep its value; the records stay byte-identical apart from the added fields and one correction: the class of a window whose request left before a stop refused the next one is `stopped_after_sending`, no longer `not_sent`; writing them contacts no provider.
- **FR-007** (AC-1..AC-5): `midigenesis_ws compose --json` and the song tool MUST return the state of every window with its source or, when not sent, the reason, made by the function that writes the record. The song tool MUST take the command's time limit (`time_limit_seconds`, 1 to 604800), so that both can be stopped by it.
- **FR-008** (AC-1..AC-5): The plain text of the command MUST give the three counts and one line with the reason for each window that is not accepted; accepted windows only as a count. The parts that a stop left out are listed once, under the stop.
- **FR-009** (AC-1..AC-5): The run tool MUST NOT send a request again by itself when the program that sends it had started, MUST keep such a request in its log, and MUST write its usage or name it as not reported. The line of a failed request MUST say whether the request left. Where an older line doesn't, a request to Claude Code MUST count as sent unless its code is known to come before the start.

### Key Entities

- **Window attempt state**: the window key, the state, attempts, the reason (never attempted only).
- **Source response**: request id, text hash, stop reason, failure code, or "offline engine", or "not recorded".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted four-window run, 4 of 4 windows have the right state and the three provider windows name the right response (test `backlog.mg_3020.ac01_window_states_with_response`).
- **SC-004**: A window whose first request was answered and whose second one the budget refused reads attempted with the first response; every stop code of a real run that refuses before sending gives `halt` (same test).
- **SC-002**: A planted record showing the unsent window as attempted, or an accepted window without a response, is rejected by the oracle (test `backlog.mg_3020.ac02_planted_state_rejected`).
- **SC-003**: The summary of a planted two-cell batch gives counts that sum to each cell's window count, and an old-format cell keeps its old counts (test `backlog.mg_3020.ac03_summary_counts`).
- **SC-005**: In an offline compose stopped by its time limit, exactly the windows of the time stop's list are never attempted, in the list and in the lines (test `backlog.mg_3020.ac01_time_stop_names_unwritten_parts`).
- **SC-006**: The real command and the song tool, stopped by the time limit, show this to a person; the test reads the text. An unsent window shown as attempted makes it fail.
- **SC-007**: In a compose whose budget ends after one request, the window of that request is attempted and every other one never attempted, without a request log (test `backlog.mg_3020.sent_parts_never_read_as_unsent`); a planted window of which nothing is known reads unknown in the list and in the text (test `backlog.mg_3020.ac01_window_states_with_response`).
- **SC-008**: In a run on the stand-in of Claude Code that answers with another model, every request that was sent is in the request log and has one line in the usage file, its window reads attempted, and a restart sends none of them again, also over a checkpoint that an older program wrote, with each code that such a program took for a refusal before sending and with one that nobody knows (test `aRefusedAnswerIsNeverSentAgain` of `test_real_validation_cli`).
- **SC-009**: After every recorded ending of Claude Code, its time limit and the person's stop, the request counts as sent; when the program can't be started, it doesn't (test `everyEndingAfterTheStartIsMarked` of `test_claude_cli_provider`). A place that starts Claude Code and forgets this makes the test of that place fail.

## Assumptions

- "Source response" means the provider response as the run's own request records saw it; answer text itself is not copied into the outcome, only its hash.
- The state is decided from what the run recorded; no request is repeated or resent to find out.
