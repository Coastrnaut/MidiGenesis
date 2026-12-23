# Feature Specification: A plan cut off at the output limit is reported as cut by song create and provider send

**Feature Branch**: `fix/cut-reply-named`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4205 (C:/GIT/MidiGenesis-tmp/alloc-4204.tsv row 2; research, docs/lab/research-review-audit/read-only-faults-2.md
at 320e237150). Acceptance: "AC-1: the result names the stop reason of every reply | AC-2: a reply with stop reason
max_tokens is reported as cut and does not count as finished, in song create and in provider send [planted: the stop
reason ignored] | AC-3: the received text is kept and named | AC-4: a correct plan inside one code fence is read, and the
result says that a fence was taken off".

Fault confirmed by reading main at 837576e347: the one-call dispatch of the studio commands
(src/cli/studio/studio_provider.cpp, from the send at :444 to the return at :474) checks only that the reply is a JSON
object; the reply's stop reason is never read. A whole JSON plan that stopped at the output limit therefore passes as a
finished plan in `studio song create` (exit 0, source model) and as `sent` in `studio provider send`. The same check
refuses a correct plan wrapped in one code fence ("not a JSON object", exit 10). Today only the mock and replay
providers run on this path, so no paid call was affected; a person pays for such a reply once a paid route uses it.

## Clarifications

### Session 2026-12-22

Autonomous run: each question was answered with the recommended default (lead standing rule), recorded here.

- Q: Where is the text of a cut reply kept? → A: In the command's result as `received` {`text`, `bytes`, `sha256`,
  `stop_reason`, `turn`}, returned once so the person can keep it. Lead correction 2026-12-22 (standing rule MG-4131
  FR-014: the raw text of an AI reply is never stored unless the person switched on transcripts): song create stores
  only the facts as `cut_reply` {`cut`, `stop_reason`, `bytes`, `sha256`, `turn`} in the draft's flow record, never the
  text, and `studio song status` shows those facts. The studio command line has no transcript store (transcripts live in
  the Qt studio), so with this path the text is never stored in the song: a known limit. The run record (`--out`) stays
  content-free about the reply: stop reason, `cut: true`, bytes and SHA-256 only.
- Q: How does song create name the stop reason of every reply? → A: `plan.replies` lists one entry per reply turn:
  {`turn`, `stop_reason`, `fence_removed`}, where turn 0 is the first reply and turn 1 the repair reply (also the `turn` of
  `received`; provider send has turn 0 only); the error result after a cut has the same list.
- Q: Which code fence counts as "one code fence"? → A: The trimmed reply starts with a line of three backticks,
  optionally followed by one word (such as `json`), ends with a line of three backticks, has no other backtick line, and
  the text between is a JSON object. Anything else is left as received.
- Q: Does a cut also stop the other user of the same dispatch (the album bible)? → A: Yes: the cut is refused in the
  shared dispatch, so every caller gets `studio.provider.reply_cut`; only song create and provider send add the
  `received` object.
- Q: What is the exit code when `--fallback offline` turns a cut into an offline plan? → A: As today for a provider
  failure with the fallback: exit 0, the fallback announced with the reason `the plan request failed
  (studio.provider.reply_cut)`, and the cut reply still named in `received`.

### Session 2026-12-23

An independent reader found that without `--json` only the error line was printed, so the text was lost. Decided unattended
with the recommended defaults (reversible).

- Q: How does a person who does not use `--json` get the text of a cut reply? → A: The failed command prints it on standard
  output, exactly as received, between two marker lines: the first says that the reply is cut off, not complete and not used
  (with stop reason, bytes and SHA-256), the last that it is not stored in the song (FR-007).
- Q: What happens to the text when a later step of the same command fails with another error (for example the output file is
  already there after the offline fallback)? → A: It is shown all the same, in both modes: `received` in the error result, or
  between the marker lines (FR-007).
- Q: And after an unexpected failure inside the program (an exception)? → A: That is not covered yet: the command answers
  `studio.internal` without the text. MG-4363 owns it (lead, 2026-12-23).
- Q: What is printed when the cut reply has no text? → A: For 0 bytes, one line that says so. For a provider failure
  `response.truncated`, which brings no text to the command, the error message says that the provider returned none.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cut plan is not taken as finished (Priority: P1)

A person asks `studio song create` for a plan. The model's reply stops at the output limit. Today the song is built from
it as if it were complete. After the fix the command says the reply was cut, does not count it as a finished plan, keeps
the text it received and names where it is.

**Why this priority**: the person pays for the reply and would get a song from half a plan without being told.

**Independent Test**: `studio song create --until plan` with a scripted reply whose stop reason is `max_tokens`.

**Acceptance Scenarios**:

1. **Given** a scripted reply that is a whole JSON plan with stop reason `max_tokens`, **When** song create runs,
   **Then** it ends with the provider exit (10) and code `studio.provider.reply_cut`, the message says the reply was cut
   at the output limit and was not used, no plan is accepted, and the result names the stop reason, the size and the
   SHA-256 of the received text, returns the text once, and says that the text is not kept in the song and how to keep
   it (save the output to a file).
2. **Given** the same reply and `--fallback offline`, **When** song create runs, **Then** the offline plan is used and
   announced with the reason naming the cut, and the cut reply is still returned and named.
3. **Given** a whole plan with stop reason `end_turn`, **When** song create runs, **Then** it ends as today and the result
   names `end_turn` for that reply.
4. **Given** the cut reply of scenario 1, **When** song create runs without `--json`, **Then** standard output holds the
   received text byte for byte between the two marker lines of FR-007, standard error holds the error line without any part
   of the text, and the song holds no part of it.
5. **Given** a cut reply followed by the offline plan, **When** a later step fails (`--out` names a file that exists),
   **Then** the command ends with that later error and still returns the text, with and without `--json`.

---

### User Story 2 - provider send says the reply was cut (Priority: P1)

**Independent Test**: `studio provider send` with the same scripted reply.

**Acceptance Scenarios**:

1. **Given** a reply with stop reason `max_tokens`, **When** provider send runs, **Then** it ends with exit 10 and code
   `studio.provider.reply_cut`, the result names the stop reason and keeps the received text, and the run file (when
   `--out` is given) says outcome `cut` with the stop reason, without the text.
2. **Given** a normal reply, **When** provider send runs, **Then** the result and run file name its stop reason and
   everything else is as today.
3. **Given** the cut reply of scenario 1, **When** provider send runs without `--json`, **Then** the text stands on standard
   output between the marker lines as in story 1, scenario 4.

---

### User Story 3 - A plan in one code fence is read (Priority: P2)

**Independent Test**: song create with a correct plan inside one fence (```` ```json ... ``` ````).

**Acceptance Scenarios**:

1. **Given** a correct plan inside exactly one code fence and nothing else, **When** song create runs, **Then** the plan
   is read as if it were bare and the result says that a fence was taken off.
2. **Given** the plan with prose around the fence, or two fences, **When** song create runs, **Then** it is refused as
   today ("not a JSON object").
3. **Given** a plan that is a JSON object but breaks a rule of the plan, inside one fence, **When** song create runs, **Then** it gets the plan's own error and the
   repair turn, as a bare broken plan does.

### Edge Cases

- A reply cut at the output limit that is not JSON at all is reported as cut (the cut is named first), not as malformed.
- An empty reply with stop reason `max_tokens` is reported as cut with 0 bytes received; without `--json` one line on
  standard output says that the cut reply had no text.
- An error with no cut reply before it (for example a malformed reply) still prints nothing on standard output without
  `--json`.
- A cut reply inside one code fence is reported as cut; the fence is not looked at.
- Warnings and logs name a cut reply only by stop reason, size and SHA-256, never by its text.
- A reply whose stop reason is missing or unknown is named as such (`none` or `unknown`) and handled as today.
- A repair turn's reply is named like the first one; a cut repair reply ends the plan request like a cut first reply.
- The provider failure "response.truncated" of a provider that reports the cut as a failure is also reported as cut.
- Nothing is resent or continued automatically after a cut: one call stays one call.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every delivered reply on this path MUST have its stop reason named in the run record and in the command
  result (song create: per reply turn; provider send: the one reply).
- **FR-002**: A reply with stop reason `max_tokens`, and a provider failure with code `response.truncated`, MUST be refused
  as cut (`studio.provider.reply_cut`, exit 10) before any other check of its text, in song create and in provider send;
  it never counts as a finished plan or a sent reply.
- **FR-003**: The text of a cut reply MUST be returned once and named in the command's result (one exception: FR-007) (text, byte count,
  SHA-256, stop reason); song create's flow record keeps only the facts (cut, stop reason, byte count, SHA-256, turn) and
  never the text; the run record keeps only the content-free fields. With transcripts off, no part of the text is found
  in the song.
- **FR-004**: After the stop-reason check and before the JSON-object check, a reply that is exactly one code fence around
  a JSON object (the opening line may carry one word of letters, digits, `-` or `_`) MUST be read as that object, and the
  result and run record MUST say `fence_removed: true`; any other wrapping is refused as today.
- **FR-005**: Settlement, budget, consent and the one-call rule MUST stay as they are: a cut reply was delivered and is
  charged; nothing is resent, continued or sent to another provider; consent (exit 8) and budget (exit 9) refusals still
  come before any send and are unchanged.
- **FR-006**: The offline fallback after a cut follows today's rule for a provider failure (only with `--fallback
  offline`, always announced): the run record's outcome `cut` counts as a provider failure for that rule.
- **FR-007**: When song create or provider send ends with an error of its own or of a later step after it received a cut
  reply, the text MUST be returned (an unexpected failure inside the program, an exception, is not covered yet: MG-4363): with `--json` as `received` in the error result; without it on standard output, exactly as received,
  between a line that says it is cut off, not complete and not used (stop reason, bytes, SHA-256) and a line that says it is
  not stored in the song. The text MUST NOT appear on standard error, and the song MUST NOT hold it (FR-003).

### Key Entities

- **Reply facts**: per reply, the stop reason, whether it was cut, whether a fence was taken off, and for a cut reply the
  received text, its size and SHA-256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a cut scripted reply, song create and provider send each end with exit 10 and `studio.provider.reply_cut`
  in 100% of runs, and the result names the stop reason and the kept text's SHA-256.
- **SC-002**: With a normal reply, both commands end as today, plus the named stop reason.
- **SC-003**: A correct plan in one fence is accepted and named as fence removed; the same plan with prose is refused.
- **SC-004**: Each case makes exactly one provider call per turn.
- **SC-005**: Without `--json`, the text of a cut reply stands byte for byte between the marker lines in 100% of the tested
  runs of both commands, a later error included, and 0 bytes of it are found in the song folder.

## Assumptions

- The scripted reply file of the studio (`mg.authored_replies`, field `stop_reason`) is how the tests give stop reasons;
  no live provider and no paid call.
- Other users of the same dispatch (the album bible) get the same cut refusal; their texts are not changed otherwise.
- The run record format keeps its version; new fields are added, none removed.
- No MGL schema or grammar change, no new MCP tool, and no change to the adapters of the in-app providers.
