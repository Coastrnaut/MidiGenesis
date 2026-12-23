# Feature Specification: A paid answer survives every way song create and provider send end

**Feature Branch**: `feat/mg-4363-paid-answer-survives`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4363 (C:/GIT/MidiGenesis-tmp/alloc-after-q.md: "cut-reply-survives-an-exception", the gap MG-4205's
FR-007 names), widened by the lead on 2026-12-23: "from the moment an answer has arrived, no error path of the studio
commands may lose it: the person sees the text or where it is, the cost is booked once, the exit code tells of the
error, and nothing is sent again." The lead's rules of 2026-12-23 for the four faults found:
(a) the place for `--out` is checked before the send (the folder exists, a file can be made there, nothing is overwritten
that isn't today); if the write still fails afterwards, the text comes on standard output, the file is named on standard
error, and the exit code tells of the error. (b) A prose answer is shown as it came, marked as not usable, and booked
once; showing isn't storing: no file and no record gets the raw text, only code, length and hash as with MG-4205.
(c) The person sees the plan or the text; the message says that it isn't stored. A rerun stays refused as uncertain; it
says so and names the way on. (d) A failed or closed standard output gives a non-zero exit code and one sentence on
standard error; if the answer can't be shown anywhere, that sentence says so. No new file is written unasked. With
`--json` the text sits in one named field of the answer, never as loose text beside it.

Faults confirmed by reading integ/round3-small at acc3e44409 (15 paths, each with file:line, in
C:/GIT/MidiGenesis-tmp/agent-alias-scratch/mg4363-paths.md):

- An exception after the send ends in the catch of the studio command runner, where the received answer is out of reach
  (src/cli/studio/studio_core.cpp:1212-1215; the same in the request runner of studio script and the album panel,
  :1295-1297). The message then says "nothing further was written", which is false after a send.
- `provider send --out` checks the output folder only after the send; when the run file can't be written, the whole
  reply is dropped with the result (src/cli/studio/studio_provider.cpp:651-653).
- A reply that is not a JSON object is dropped by provider send (:647) and song create (studio_song.cpp:566, :609-626);
  MG-4205's test asserts that this stays so (tests/cli/studio/song/song_flow_check.cpp:660-661).
- When song create can't store what the planner made of the reply (a full disk), the paid plan is lost and nothing names
  it (studio_song.cpp:592, :638); when the plan is stored but the flow record is not, a rerun asks the provider again.
- The output of a command is never checked: with a closed or full standard output the command ends with exit 0 or 10 and
  nobody learns that the answer was not shown (studio_core.cpp:583-616).

## Clarifications

### Session 2026-12-23

The lead's rules of 2026-12-23 (quoted under Input) settle the main questions. The rest take the recommended default
under the lead's standing rule and are recorded here.

- Q: Which answers does this cover? → A: Every reply a provider delivered with text to `studio song create` or
  `studio provider send`, whichever way the command was run (the command line, studio script, the album panel), from the
  moment it arrived. Replies of other commands (album bible, critique, auto) are not changed by this feature.
- Q: When does an answer count as seen or kept? → A: Seen: the command's own result holds it (provider send: `reply`;
  an error: `received`) and that result reached standard output. Kept: song create stored the plan made from it and the
  draft's flow record has reached the plan step (`studio song status` shows it, source model). A plan the planner refused
  and that a repair reply replaced counts as answered: once the flow has reached the plan step, it is not shown. Every
  other ending shows it.
- Q: Does the check of standard output (FR-011) cover every studio command or only song create and provider send? → A:
  Every studio command: the result of every command goes through the one shared output step, and a silent exit 0 on a
  failed output is wrong for all of them. Only the second half of the sentence (the reply) is specific to the two
  commands.
- Q: Which reruns of song create are refused (FR-010)? → A: Only those whose plan request has an arrived reply that the
  flow did not take up: the request has no stored result, or a stored result that the flow record does not name (a plan,
  or the refusal of a plan). A reply that was shown and closed (cut, prose, provider failure closed as failed, a plan the
  planner refused whose refusal the flow record names) leaves a closed attempt; a rerun asks again as today, because the
  person chose to send again after seeing the reply.
- Q: What does `usable` mean in `received`? → A: Whether the reply could have served as the command's answer: true for a
  whole JSON object reply (shown only because the command failed after it), false for a cut reply, for one that is not
  a JSON object, and for a plan the planner refused (reader AA, 2026-12-23: such a plan could not have served). A refused
  plan is `usable: false` from the moment of the refusal, also when the repair turn was never sent or when the refusal
  could not be stored (reader II, 2026-12-23).
- Q: Is `received_earlier` present when there was only one reply? → A: No: it appears only when two or more replies were
  neither seen nor kept, so a single reply's result is MG-4205's shape plus `usable`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An answer is never thrown away by an error after it arrived (Priority: P1)

A person runs `studio song create` or `studio provider send` with a paid provider. The answer arrives, and then
something fails: an unexpected exception, a write to the song store fails (a full disk), or a later step refuses. The
person still gets the answer, or is told where the song keeps the plan made from it, and the exit code says that the
command failed.

**Why this priority**: The answer is paid for; losing it means paying again for the same request.

**Independent Test**: core.mg4363.answer_after_exception and core.mg4363.answer_after_write_failure. The second one makes
each store write of the command fail from that write on, or throw at it.

**Acceptance Scenarios**:

1. **Given** a provider answer has arrived, **When** the command then ends in an exception, **Then** with `--json` the
   error result holds the answer in `received`, without it the answer stands between the two marker lines on standard
   output, the exit code is 1, and the message says the answer had arrived, was booked once and nothing was resent.
2. **Given** a provider answer has arrived in song create, **When** any write of the song after the send fails, **Then**
   the answer is shown, or song status shows the plan made from it, and the exit code is not 0.
3. **Given** a song create that ended this way, **When** the person runs the same command again, **Then** nothing is
   sent: it is refused as uncertain (exit 7), says why, and names `--abandon-uncertain`, or it goes on from the kept plan.

---

### User Story 2 - The run file of provider send can't cost the answer (Priority: P1)

A person runs `studio provider send --out FILE`. A wrong folder is refused before anything is sent. If the file still
can't be written after the send (a full disk), the answer is shown and the file is named.

**Why this priority**: Today a typo in a folder name costs a paid answer.

**Independent Test**: core.mg4363.answer_after_out_failure.

**Acceptance Scenarios**:

1. **Given** `--out` names a file in a folder that does not exist, **When** provider send runs, **Then** it ends with exit
   3 and `studio.io.output` before any reservation or send, and the message says nothing was sent.
2. **Given** `--out` names a place where the save fails after the send, **When** provider send runs, **Then** the answer
   is shown (`received` with `--json`, the marker lines without it), standard error names the file that was not written,
   the exit code is 3, and no file exists at that place.

---

### User Story 3 - A prose answer is shown as it came (Priority: P2)

A provider answers with prose instead of a JSON object. The person sees the prose, marked as not usable, and it is booked
once.

**Why this priority**: Prose is still a paid answer and may hold what the person wanted to know.

**Independent Test**: core.mg4363.prose_answer_shown.

**Acceptance Scenarios**:

1. **Given** a prose reply, **When** provider send or song create runs, **Then** it ends with exit 10 and
   `studio.provider.malformed_reply`. The prose is in `received` with `usable: false` (with `--json`) or between the
   marker lines "not a JSON object, not usable" (without it). One attempt is booked, and no file or record holds the
   prose.

---

### User Story 4 - A failed standard output is never silent (Priority: P2)

A person pipes the command into a program that closes early, or redirects it to a full disk. The command ends with exit
3 and one sentence on standard error. If the answer could not be shown anywhere, the sentence says so, with its size and
SHA-256.

**Why this priority**: Today the exit code reports success while the answer is gone.

**Independent Test**: core.mg4363.answer_stdout_fails.

**Acceptance Scenarios**:

1. **Given** standard output fails, **When** any studio command ends, **Then** the exit code is 3 and standard error holds
   one sentence `error: studio.io.stdout: ...` that says standard output could not be written.
2. **Given** standard output fails and a provider answer was not kept in the song, **When** provider send or song create
   ends, **Then** that sentence says the answer could not be shown anywhere and is not stored. It names the answer's bytes
   and SHA-256 and says it was booked once and nothing was resent. It holds no part of the text, and no file is written.

### Edge Cases

- An answer without any text (a cut reply with 0 bytes): MG-4205's line "cut-off reply without any text", as today.
- Two replies in one song create (turn 0 refused, then the repair turn fails): every reply that is neither seen nor kept
  is shown. `received` is the last such reply (MG-4205's object), and `received_earlier` lists the ones before it in turn
  order. Without `--json` each one has its own pair of marker lines, in turn order.
- Turn 0 refused and the repair reply became the plan: a plan the planner refused and that a repair reply replaced counts
  as answered. Once the flow has reached the plan step, it is not shown, also when a later step fails. Until then it is.
- Turn 0 refused and the repair turn can't be sent (the budget allows one request, or its record can't be written): turn
  0 is shown, marked "refused, not usable".
- A plan was refused and the flow record could not save the refusal: the reply is shown, and a rerun is refused as
  uncertain (FR-010), because the song can't tell that this answer was already seen.
- The answer was used and kept (song create reached the plan step): a later failure doesn't print the answer again. The
  error names the draft (`draft` in the result, or a sentence on standard error without `--json`).
- An exception or a refusal before the send (consent, budget, an existing `--out` file, a missing folder): unchanged,
  because nothing arrived. The message "nothing further was written" stays there.
- Standard error fails too: nothing more can be done; the exit code still tells.
- A dry run sends nothing: unchanged.
- A script line (`studio run`, `studio replay`): its reply goes into the script command's own result with its line
  (FR-002). Today the script's provider rule stops provider send and song create before any line runs.
- A closed standard output on Linux and macOS (a pipe whose reader ended): the write fails and FR-011 holds (exit 3 and
  the sentence); the signal SIGPIPE is ignored, so it doesn't end the program first.

## Known gap: a paid plan that is stored but not taken up (a separate item)

When song create stored the planner's plan but could not write the flow record, the plan is in the song and was paid
for, yet a rerun can only refuse it as uncertain (FR-010) and name `--abandon-uncertain`, which asks again and is paid
again. Taking the stored plan up would cost nothing. This feature does not do that: it is a separate item, with its own
MG id from the lead (reader AA fault 5, 2026-12-23). Until then the error and docs/cli/README.md say plainly that
`--abandon-uncertain` asks and pays again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: From the moment a provider reply with text has arrived in song create or provider send, the command MUST
  hold the reply and its facts (stop reason, bytes, SHA-256, turn) until it ends. It holds them outside anything that can
  fail or throw, in the command-line runner and in the request runner (studio script, the album panel).
  The part of an answer that came with a call that failed (MG-4260's `refusedText`: a broken stream, a body read only as
  far as it came) is such a reply too, held as cut (`usable: false`).
- **FR-002**: Every way such a command ends in an error MUST show each reply that is neither seen nor kept. With `--json`
  it goes in the error result's one field `received` {`text`, `bytes`, `sha256`, `stop_reason`, `turn`, `usable`}, plus
  `received_earlier` (a list of such objects) when there were several, and never as loose text beside the envelope.
  Without `--json` it goes on standard output between two marker lines. MG-4205's object and lines for a cut reply stay
  as they are, with `usable: false` added. `usable` is true only for a whole JSON object reply that was not refused (a
  plan the planner refused is `usable: false` from the refusal on: a turn 0 with or without a repair turn after it, and a
  repair reply the planner refused too); `received_earlier` is
  absent when only one reply is shown. A song create that succeeds after an announced offline fallback also returns
  such a reply as `received` in its result (as MG-4205 does for a cut reply). A plan the planner refused and that a repair
  reply replaced counts as answered: once the flow has reached the plan step, it is not shown. No other reply is missing
  from a success.
  `studio run` and `studio replay` hand each such reply of their lines on in their own result (`received`,
  `received_earlier`, each with `line`, the script line), or without `--json` between the marker lines with "script line
  N, " before the stop reason; the transcript keeps only the line's `result_sha256`. Today a script line cannot receive a
  reply at all: the script's provider rule allows only the bare words `mock` and `replay`, which name no mock script, so
  provider send and song create stop before any line runs (reader AA, 2026-12-23). This sentence keeps a later change of
  that rule from losing a reply.
- **FR-003**: The marker lines of a whole reply that was not used are "----- start of the provider's reply: received, not
  used (stop reason S, N bytes, SHA-256 H) -----" and "----- end of the provider's reply: it is not stored in the song
  -----". For a reply that is not a JSON object they are "----- start of the provider's reply: not a JSON object, not
  usable (stop reason S, N bytes, SHA-256 H) -----" and the same end line; for a plan the planner refused, "refused, not
  usable" stands in place of "not a JSON object, not usable". The text stands between them exactly as received.
- **FR-004**: A reply MUST NOT be stored by itself (MG-4131 FR-014): no file (the `--out` run file included) and no song
  record gets its text. Records keep only stop reason, length and SHA-256, as with MG-4205. The text MUST NOT appear on
  standard error.
- **FR-005**: An exception after the arrival MUST end with exit 1 and `studio.internal`. The message says the answer had
  arrived, that it is returned with this error (or, when it was kept, that the plan made from it is kept on the named
  draft branch), that it was booked once and that it was not resent. "Nothing further was written" MUST NOT be said
  after a send.
- **FR-006**: provider send MUST check the `--out` place before the reservation and the send. The folder exists and is a
  folder, the place is outside the project, an existing file is refused unless `--overwrite` is given (as today), and a
  file can be made there: a probe file is created next to the target and removed at once. A missing folder, or a place
  where no file can be made, ends with exit 3 (`studio.io.output`); a place inside the project or an existing file ends with exit 7
  (`studio.output.inside_project`, `studio.output.exists`) as today. Each refusal says nothing was sent.
- **FR-007**: When the `--out` write fails after the send, provider send MUST show the reply (FR-002), name the file and
  the reason on standard error, and end with exit 3 (`studio.io.output`). This holds as well when the reply was cut or
  not a JSON object: the run file's error wins (exit 3), and its message goes on with the provider's code and message
  (`studio.provider.reply_cut` or `studio.provider.malformed_reply`), so both are named.
- **FR-008**: provider send and song create MUST show a reply that is not a JSON object (FR-002, FR-003) with
  `usable: false`, end with exit 10 (`studio.provider.malformed_reply`) and book it once. song create sends no repair
  turn for it (as today). MG-4205 expects such a reply to print nothing; that expectation changes openly, through an
  amendment in MG-4205's spec folder that names MG-4363.
- **FR-009**: When song create can't store the planner's result or the flow record after an arrival, the reply MUST be
  shown (FR-002) unless the flow has reached the plan step with it. The message says that it is not stored.
- **FR-010**: A rerun of song create MUST send nothing when the draft's plan request has an arrived reply that the flow
  did not take up (the request has no stored result, or a stored result the flow record does not name: a plan, or the
  refusal of a plan). It is refused as uncertain (exit 7, `studio.song.uncertain`), says why, and names
  `--abandon-uncertain` as the way on. A request whose reply was shown and whose attempt was closed (cut, not a JSON
  object, provider failure, a plan the planner refused) is asked again on a rerun, as today. A refused plan is closed only
  when the flow record names the refusal.
- **FR-011**: Every studio command MUST check its standard output after writing its result. When the write failed, the
  command ends with exit 3 and writes one sentence on standard error: `error: studio.io.stdout: standard output could not
  be written`. When a provider reply was neither seen nor kept, the sentence goes on: "; the provider's reply (N bytes,
  SHA-256 H) could not be shown anywhere and is not stored; it was booked once and nothing was resent". No file is
  written instead.
- **FR-012**: Each reply MUST be booked exactly once: one budget attempt per send, settled once. When the settle can't be
  written, the attempt stays at its reservation with today's warning. No error path reserves, sends or settles again.
- **FR-013**: When song create fails after the flow reached the plan step with a model plan, the error MUST name the
  draft: `draft` in the result, or without `--json` one sentence on standard error that names the draft branch.
- **FR-014**: docs/cli/README.md MUST say what is shown after an arrived reply, the check of `--out` and the failed
  standard output. It MUST NOT say any more that the text is lost after an unexpected internal error.

### Key Entities

- **Arrived reply**: a delivered reply with text. It has the text (held only in memory until the command ends), stop
  reason, bytes, SHA-256, turn, usable, and whether it was seen or kept.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every store write of song create and provider send that fails or throws after the send, 100% of the
  runs show the reply or keep its plan, and end with a non-zero exit code (a sweep over every write: for song create with
  a valid plan, a refused plan and prose, for provider send with a JSON object and prose).
- **SC-002**: In 100% of the tested endings exactly one budget attempt exists per send, and a rerun of song create over a
  reply that the flow did not take up, or over a kept plan, sends nothing.
- **SC-003**: A missing `--out` folder is refused with no reservation and no send in 100% of runs.
- **SC-004**: A prose reply is shown byte for byte in 100% of runs, with and without `--json`, and is found in no file and
  no song record.
- **SC-005**: With a failed standard output, every studio command run in the tests ends with exit 3 and the one sentence.

## Assumptions

- The person keeps the shown text by saving the output; the studio command line has no transcript store (MG-4205).
- The mock provider stands in for a paid one; no provider is called in the tests.
- No registered experiment reads the error output of these two commands, or their exit code on a failed standard output.
  If one does, that part stops and goes to the lead.
- The `--out` checks before the send are the ones the command makes today (folder, inside the project, existing file),
  plus the probe of FR-006. The probe is the only file written before the send. It sits in the folder the person named
  and is removed at once, so it is not a new file left unasked.
