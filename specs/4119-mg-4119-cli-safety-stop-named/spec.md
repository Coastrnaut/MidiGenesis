# Feature Specification: A safety stop by Claude is recorded as a safety stop and never sent again unchanged (MG-4119)

**Feature Branch**: `feat/mg-4119-safety-stop`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-4119 (predecessor MG-3907), research 2026-12-22 (two real songs; a replay of one of them), lead
2026-12-22. A Claude Code reply stopped by Claude's safety check has this shape: Claude Code writes a notice, then a user
message of its own marked `isSynthetic` and `refusal_retry` (it tries once more), then, when the second try is stopped too,
a system event `model_refusal_no_fallback` that names a category (`api_refusal_category`), a message of Claude Code itself
(model `<synthetic>`, stop_reason `refusal`) and a result with is_error true, stop_reason `refusal` and terminal_reason
`api_error`. Up to build a9fe87a1e0 it was recorded as `cli.model_swap`; since MG-3912 as `cli.error_result`, whose next
step is a rerun and which counts toward the stop for repeated errors; and without allow_continuation the factory takes
Claude Code's own retry message for a continuation, ends the process and holds the cell as `factory.cli_continued`.
Lead additions: old records are judged by their stream; text that came before the stop is kept as incomplete; a continued
reply that ends in a safety stop is a safety stop, with and without allow_continuation; the studio offers no way to send the
same request again unchanged; the words say what a person can do.

## Clarifications

### Session 2026-12-22

- Q: Should the factory end Claude Code at its retry message, or let it finish? → A: Let it finish; the retry message is not a continuation (FR-005), and the final result names the stop.
- Q: Should the record keep Claude Code's explanation text of the stop as well as the category? → A: No; the category only (FR-004). The explanation stays in stream.jsonl in the run folder.
- Q: How does `factory status` count a new safety-stopped cell? → A: As refused (like a cell the model declined), named "stopped by Claude's safety check" with the next step (FR-013).
- Q: What decides an old record when its stream.jsonl is missing? → A: The record's code alone; without a stream nothing is called a safety stop (Edge Cases).
- Q: Does a safety stop in one run of an interleave stop the other runs? → A: No; like any held cell it stops nothing, and every run goes on (FR-006).
- Q: What happens to a song that came from Claude Code's own second try after a safety stop (lead 2026-12-22)? → A: It is kept and held with its own reason, `factory.safety_retried`, and counts only after a person accepts it with `factory accept-retry`; the record names how often Claude Code tried again (FR-014 to FR-016). Research decides later whether such a song may count by default; that changes only the default.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A safety stop is named as one (Priority: P1)

A person runs a factory batch with Claude Code. One cell's reply is stopped by Claude's safety check. The run's output,
the cell's record and `factory status` say that Claude's safety check stopped this request, that it was not sent again,
and what to do: write the brief differently or leave the song out.

**Why this priority**: today the cell is filed as a model swap, an unknown error or a continuation, each with a rerun as
its next step, which sends the same request again.

**Independent Test**: made-up streams of this form, read by the stream reader and by a factory run with a stand-in for
Claude Code; check the code, state, class, record and next step.

**Acceptance Scenarios**:

1. **Given** a stream with the retry message, the system event `model_refusal_no_fallback` with a category, a Claude Code
   message (`<synthetic>`, stop_reason `refusal`) and a result with is_error true and stop_reason `refusal`, **When** it is
   read, **Then** the code is `cli.safety_stop`, the answer is not ok and it is not marked to be sent again by itself.
2. **Given** such a stream in a factory cell, **When** the run records it, **Then** the state is `held`, the class is
   `safety_stop`, the record holds a `safety_stop` block (category, stop_reason, terminal_reason, the number of safety
   stops Claude Code reported, the number of retry messages seen), and the next step reads: "Claude's safety check stopped
   this request; it was not sent again. Write the brief differently in a new plan, or leave this song out."
3. **Given** a result with is_error true and stop_reason `refusal` but no system event, **When** it is read, **Then** it is
   a safety stop too, with category `unknown` (the result decides).
4. **Given** a stream with a really different model in an assistant message (not `<synthetic>`), **When** it is read,
   **Then** the code is still `cli.model_swap`.

---

### User Story 2 - Never sent again unchanged (Priority: P1)

The run goes on with the other cells. It never takes the stopped cell again, and `factory rerun --cell N` refuses it,
because in one run folder the brief and the plan are fixed, so a rerun would send the same request again.

**Independent Test**: a stand-in run with three cells, the second ending in a safety stop: the first and third are sent,
the run does not stop, a second `factory run` sends nothing, `factory rerun --cell 2` is refused with zero sends.

**Acceptance Scenarios**:

1. **Given** a cell ended in a safety stop, **When** `factory run` runs again on the folder, **Then** the cell is not sent.
2. **Given** the same, **When** `factory rerun --cell N` is asked, **Then** it is refused with
   `factory.safety_stop_unchanged` before consent and before any send, and the message says: Claude's safety check
   stopped this request; it is not sent again unchanged; write the brief differently in a new plan, or leave the song out.
3. **Given** an interleave where one run's cell ends in a safety stop, **When** it goes on, **Then** the other positions
   are sent, the stopped cell is not taken again, and a rerun of it is refused the same way.
4. **Given** an old record whose code is `cli.model_swap`, `cli.error_result` or `factory.cli_continued` while its
   `stream.jsonl` shows a safety stop (a result with stop_reason `refusal`, or the system event, or a retry message) and no
   model other than `<synthetic>` and the pinned one, **When** `factory rerun --cell N` is asked, **Then** it is refused
   the same way: the stream decides, not only the code.

---

### User Story 3 - Not an unknown error, not a continuation (Priority: P1)

A safety stop never counts toward the stop for repeated errors, never stops or pauses the run, and is never taken for a
continuation, with or without allow_continuation, in run, rerun (when allowed by a new plan) and interleave alike.

**Acceptance Scenarios**:

1. **Given** two cells in a row ended in safety stops, **When** the run goes on, **Then** it does not stop with
   `factory.repeated_error` and sends the next cell; the same unknown error twice in a row still stops it.
2. **Given** an arm without allow_continuation, **When** Claude Code writes its retry message after a safety stop,
   **Then** the factory does not end the process as a continuation; the stream is read to its end and the cell is a
   safety stop, not `factory.cli_continued`.
3. **Given** an arm with allow_continuation and a stream of a reply with text, the retry message and a final safety stop,
   **When** it is recorded, **Then** the class is `safety_stop`, not `continued`, and nothing is joined.

---

### User Story 4 - Text before the stop (Priority: P2)

Text of the model that came before the stop is kept to read, named as incomplete, never joined and never filed as a song.

**Acceptance Scenarios**:

1. **Given** a safety-stopped stream with model text before the stop, **When** it is recorded, **Then** the text is in
   `reply.txt`, the record's `safety_stop` block says `text_kept` true and `incomplete` true, no `joined.txt` is written,
   and `factory post` on it is refused with `factory.reply_incomplete`.
2. **Given** the same attempt, **When** `factory record event --kind result --attempt` or `factory record from-cell` is asked,
   **Then** it is refused, the message names the class, and nothing is filed.

---

### User Story 5 - The studio and old records (Priority: P3)

In the studio, a Claude Code send stopped by the safety check says so in plain words and leaves no control that sends the
same request again unchanged. Old records are not rewritten; `factory status` names old records that were safety stops.

**Acceptance Scenarios**:

1. **Given** a studio verb send through Claude Code whose stream is a safety stop, **When** the reply arrives, **Then** the
   status names `cli.safety_stop` with the plain words, nothing is written, nothing is sent again, and the send control is
   disabled until the person builds a new request.
2. **Given** a run folder with an old attempt of US2 scenario 4, **When** `factory status` is asked, **Then** it names
   that cell as "a safety stop recorded under an older name", and the record file stays byte for byte the same.
3. **Given** an old `cli.model_swap` record whose stream shows another model, **When** `factory status` is asked, **Then**
   it is not named.

### User Story 6 - A song from Claude Code's own second try is held for a person (Priority: P2)

Claude Code tries once more by itself after a safety stop. When that second try gives a complete answer, the song is kept
but held: the record says that Claude Code tried again by itself and how often, and the song counts only after a person
reads it and accepts it.

**Acceptance Scenarios**:

1. **Given** a stream with a stopped first answer, Claude Code's retry line and a complete second answer, in an arm that
   allows no continuation or with model text before the stop (FR-017), **When** a factory cell records it, **Then** the state is `held`, the class `safety_retried`, the code `factory.safety_retried`,
   `reply.txt` holds the answer, nothing is joined, the record's `safety_stop` block names `retries` and `safety_stops`,
   and the next step says how to accept it.
2. **Given** such a cell, **When** `factory post` is asked before acceptance, **Then** it is refused with
   `factory.safety_retry_unaccepted`; **When** a person runs `factory accept-retry --run DIR --cell N --author NAME
   --reply-sha256 SHA` with the sha256 of reply.txt, **Then** `acceptance.json` is written beside the attempt (the record
   never changes) and post, import and status then treat the song as replied, accepted by that person.
3. **Given** a wrong sha256 or a cell that is not of class `safety_retried`, **When** `factory accept-retry` is asked,
   **Then** it is refused with `factory.accept_retry` and nothing is written.

### Edge Cases

- No result line and no retry message: the outcome is unknown (`cli.uncertain`), as today.
- A result with is_error false and stop_reason `refusal`: unchanged, class `refused_by_model` (the model declined).
- A retry message followed by a good final answer (is_error false): not a safety stop; FR-017 decides: held as
  `safety_retried` for a person (US6), or an answer with a mark.
- A class that a later version adds: not filed and not built until it is named as a finished answer (FR-019).
- A usage limit named in the same result (MG-4047) stays first, because it stops or pauses the whole run; the safety
  block is still recorded.
- Void sessions (isolation rules), the API key source and a real model swap stay first, as today.
- An old record without `stream.jsonl`: status names nothing and the rerun follows the record's code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Claude Code stream whose result has is_error true and stop_reason `refusal` MUST be read as a safety stop:
  code `cli.safety_stop`, kind refusal, not sent again by itself.
- **FR-002**: The safety stop MUST be decided after the isolation, API key, model-swap, missing-result, turn-limit,
  dollar-budget and usage-limit rules and before every other error rule (execution error, throttle, login, overload,
  unknown error); the full order is in contracts/safety-stop.md, rule 1.
- **FR-003**: Claude Code's own messages (`<synthetic>`) MUST never count as another model; a real other model MUST still
  give `cli.model_swap`.
- **FR-004**: The stream record MUST hold a `safety_stop` block for a safety stop: category (the system event's
  `api_refusal_category`, else `unknown`), stop_reason, terminal_reason (or empty), safety_stops (as Claude Code reported it, or none)
  and retries (the retry messages seen).
- **FR-005**: A Claude Code user message marked `isSynthetic` and `refusal_retry` MUST NOT count as a continuation, so the
  factory never ends the process at it and never adds it to the continuation signs.
- **FR-006**: A factory cell with a safety stop MUST be `held`, class `safety_stop`, code `cli.safety_stop`, with the
  `safety_stop` block in its record and the next step of US1 scenario 2, and MUST NOT stop or pause the run. It MUST be
  classified before the continuation and output-limit rules, in run, rerun and interleave.
- **FR-007**: Model text that came before the stop MUST be kept in `reply.txt` with `text_kept` and `incomplete` set in the
  block, never joined; `factory post` MUST refuse class `safety_stop` with `factory.reply_incomplete`.
- **FR-008**: `factory run` MUST NOT send a cell again once it has an attempt (unchanged). `factory rerun --cell N` MUST
  refuse with `factory.safety_stop_unchanged`, before consent and any send, a cell whose last attempt is a safety stop:
  its record says `cli.safety_stop`, or its record says `cli.model_swap`, `cli.error_result` or `factory.cli_continued`
  and its stream shows a safety stop and no model other than `<synthetic>` and the pinned one.
- **FR-009**: A safety stop MUST NOT count toward the repeated-error stop.
- **FR-010**: `factory status` MUST name each cell of FR-008's second case as "a safety stop recorded under an older
  name"; no record file is rewritten.
- **FR-011**: In the studio, a Claude Code send that ends in a safety stop MUST show the code and the plain words, write
  nothing, send nothing again by itself and leave no control that sends the same request again unchanged.
- **FR-012**: The message of `cli.safety_stop` MUST say: Claude's safety check stopped this request; it was not sent
  again; write the brief differently, or leave the song out.
- **FR-013**: `factory status` MUST count a cell whose last attempt is a safety stop as refused and name it "stopped by
  Claude's safety check" with its next step.
- **FR-014**: A Claude Code answer that is ok after one or more retry lines MUST be held with class `safety_retried` and
  code `factory.safety_retried`, before the continuation rules; reply.txt keeps the answer; nothing is joined; the
  `safety_stop` block names `retries` and `safety_stops`.
- **FR-015**: `factory accept-retry --run DIR --cell N --author NAME --reply-sha256 SHA` MUST write `acceptance.json`
  (schema `mg.factory.retry_acceptance/1`: cell, author, accepted_at, reply_sha256) beside the last attempt only when
  its class is `safety_retried`, the sha256 is that of reply.txt and no acceptance exists; otherwise it refuses with
  `factory.accept_retry` and writes nothing. The attempt record never changes.
- **FR-016**: Until it is accepted, `factory post` MUST refuse a `safety_retried` attempt with
  `factory.safety_retry_unaccepted`; after it, post, import (`factory record event --attempt` and `factory record from-cell`)
  and status treat it as replied, accepted by the person.
- **FR-017**: Research's ruling of 2026-12-22 replaces FR-014's default: an ok answer after Claude Code's own retry is held
  as `safety_retried` when the arm allows no continuation, or when model text (thinking is no text) came before the stop;
  with `allow_continuation` and no text before the stop it is an answer marked by the `safety_stop` block (stops, retries,
  category) under the usual join checks, accepted by no person. Every cell with such a block counts once in the status count
  `safety_stopped` and carries `safety_stop: true` in its bench part, so a later comparison of arms can report it as its own group. That reporting (point 5 of the ruling: its own group, main
  figures with and without it) is MG-4164 and not part of this feature: comparisons don't separate these answers yet; do it by hand.
- **FR-018**: A second try that ends at the output token maximum (Claude Code's limit error after a retry line) MUST be held,
  class `safety_retry_limit_reached`, code `factory.safety_retry_limit_reached`, naming both reasons; the text that came is
  kept as incomplete, `factory post` refuses it and the rerun refuses it as in FR-008 (lead 2026-12-22, real case w471).
- **FR-019**: `factory record event --kind result --attempt`, `factory record from-cell` and `factory post` MUST file or build
  only a finished answer: class `ok` with state `replied`, or class `safety_retried` that a person accepted. Every other class,
  one that the program does not know, and a record without a class MUST be refused with the class in the message, and nothing is
  written. This replaces the list of refused classes and the state `held` of MG-3689 FR-005 (reader's finding, lead 2026-12-22).
- **FR-020**: The song's result event, and the song header's `from_cell` part, MUST carry the mark of an answer that came after a
  safety stop: `safety_stop` with `stops`, `retries`, `category` and, when a person accepted it, `accepted_by`.

### Key Entities

- **Safety stop block** (stream record and attempt record): category, stop_reason, terminal_reason, safety_stops,
  retries, text_kept, incomplete.
- **Old safety stop**: an attempt recorded under an older code whose stream shows a safety stop and no other model.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every made-up safety-stop stream tested (with and without the system event, with and without text before
  the stop, with and without allow_continuation, in run and interleave) is a safety stop; a planted return to today's rule
  order, and a planted retry message counted as a continuation, each fail a test.
- **SC-002**: 0 sends for a rerun of a safety-stopped cell, new or old record; 0 runs stopped by safety stops alone.
- **SC-003**: Every stream tested with a real other model gives `cli.model_swap`.
- **SC-004**: 0 record files rewritten by `factory status`; every old-name case of the test folder is named, the other
  model case is not.
- **SC-005**: In the studio test the send control is disabled after a safety stop and the status names the code.
- **SC-006**: For each class that is no finished answer, one attempt made by the runner is refused by the import with its class
  named and 0 result events written; an accepted second try is imported on both ways with its mark.

## Assumptions

- The real streams are read only for their shape; every fixture is made up and holds no real text.
- "A recorded brief edit" (ledger AC-3) is a new pool and plan in a new run folder: in one run folder the pool and the
  plan are pinned (and an approved plan refuses changed bytes), so a rerun there is always the same request (lead decision
  2026-12-22, approved by the lead).
- The factory lets Claude Code finish after its retry message (Clarifications): Claude Code's retry carries a changed
  instruction, it is no resend by MidiGenesis, and ending it would lose the result that names the stop (reversible lead
  decision).
- A usage limit outranks a safety stop because it changes what the whole run does.
- The studio's verb panel already drops the request after a failed send; this feature adds the words and a test, and
  changes the studio further only if a resend control is found.
