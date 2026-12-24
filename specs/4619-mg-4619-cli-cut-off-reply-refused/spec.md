# Feature Specification: A cut-off or empty Claude Code reply is a typed failure, never a complete answer

**Feature Branch**: `spec/t1-cli-cutoff` (ledger id MG-4619, spec folder `specs/4619-mg-4619-cli-cut-off-reply-refused`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4619, T1 sending repair (research R168, R170 callers list, R174 per-caller checks; decision 446, dialogue B).
Callers list: `C:/GIT/MidiGenesis-tmp/research-r/R170/result.tsv` (17 rows). Checks and tests per caller:
`C:/GIT/MidiGenesis-tmp/research-r/R174/result.tsv`.

## Background (facts at main 06256a9e23)

- The Claude Code stream reader marks a reply as a success once a result line arrives and, when the result carries no
  stop reason, writes "end_turn" in its place (`src/ai/provider/claude_cli_stream.cpp:485-496`).
- The Claude Code verb transport passes `ok` and the text up and drops the stop reason (`src/gui/cli_verb_transport.cpp:121-130`);
  the verb result has no stop-reason field (`src/gui/ai_verb_transport.h:24-41`). The API route refuses a reply cut at the
  output limit as `route.api.reply_cut_off` (`src/ai/api_verb_route.cpp:356-365`).
- Live harm: the Proof E writer (`src/orchestration/sentence_song.cpp:261-262`) commits a chart whose checker says
  "no END OF SONG line: the chart is cut off" (`src/ai/verb_reply.cpp:138`) to the run's draft branch, then spends repair
  sends that cannot add END OF SONG (`chart_patch.cpp:165`), so the run ends `repair_refused` with the cut song on the draft.
- Proof E repair refuses only an empty reply (`src/orchestration/chart_repair.cpp:432`); a block cut cleanly between rows can
  replace a pattern with a shorter one.
- Ask shows a cut-off answer as complete; the studio Claude Code call record (`src/qt/cli_studio_route.cpp:819-822, 848-878`)
  has no stop reason; an empty reply to Create, Global change or Section edit is shown as "The AI declined".
- The song factory classifies a reply whose stop reason was not reported as `ok` / `replied` (`src/ai/factory/factory_run.cpp:270-280`).

## Clarifications

### Session 2026-12-24

Autonomous run: each question is answered with a documented default (lead decision, reversible), using research's R174 rulings.

- Q: Should the Proof E writer refuse whenever the chart checker reports any refusing finding, or only when the song is cut off? → A: Only when the song is cut off: the chart has no END OF SONG line, or its reading stopped with a fatal error. Other reader errors still go to repair as today. The industrial-metal case (`write_industrial_error.txt`, one error, one confirmed repair) must stay green. R174 row 1 says "diagnostics non-empty", but that would remove repair for every error repair exists to fix.
- Q: Should the Claude Code route pass replies through the API route's response normalising step, as the ledger acceptance says? → A: No. The provider keeps max_tokens and context-window stops as stop reasons (R174 ruling 4). The verb route refuses them as the API route does (ruling 2). Normalising at the provider would change the factory's held/truncated classes. The acceptance wording gets a wording note.
- Q: When Claude Code reports no stop reason and the verb has no shape to check (Ask), is the answer refused or shown? → A: It is shown, with the notice T5. Refusing would discard a paid answer that is most likely whole. Create, Global change and Section edit keep their shape checks, which already refuse a cut song.
- Q: How does Proof E repair tell that a block was cut between rows? → A: Only when Claude Code reported no stop reason: the reply block's length, in ticks once read in the run's dialect, is compared with the block sent. A shorter block is refused as `chart.repair.reply_cut_off`. When a stop reason was reported, max_tokens and context-window replies already fail at the transport, and a shorter block after end_turn is accepted as today.
- Q: Which tests prove the Claude Code verb route? → A: `tests/gui/test_verb_reply_kept.cpp`, which drives the real Claude Code verb transport over the fake Claude Code program. `test_mg4048_verb_reply_refused` covers the API route and keeps its cases unchanged as a regression.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cut-off Proof E song never reaches the draft (Priority: P1)

A person runs Proof E over Claude Code. The reply's song stops before its END OF SONG line (the output limit was reached, or
Claude Code did not say how the reply ended). The run refuses the song before anything is written to the draft branch and
before any repair is offered, says why, and sends nothing again.

**Why this priority**: this is the live harm: a broken song lands on the draft and repair sends spend usage for nothing.

**Independent Test**: replay a write reply whose chart lacks END OF SONG (with and without a stop reason) through the Proof E
flow test; the run ends `cut_off` with code `proof_e.reply_cut_off`, no draft commit and exactly one send.

**Acceptance Scenarios**:

1. **Given** a write reply with no stop reason and a chart cut before END OF SONG, **When** the writer checks it, **Then** the
   run outcome is `cut_off`, the code is `proof_e.reply_cut_off`, the draft branch head is unchanged, the run says no song is on
   the draft and the run counts one send.
2. **Given** a write reply stopped at the output limit, **When** it arrives, **Then** the send fails as
   `route.cli.reply_cut_off`, nothing is committed and no repair is offered.
3. **Given** a complete write reply with an end-of-turn stop, **When** it arrives, **Then** the run behaves as today.

---

### User Story 2 - Every studio verb over Claude Code knows when a reply was cut or empty (Priority: P1)

Create, Global change, Section edit and Ask over Claude Code treat a reply stopped at the output limit or at the context
window exactly as the API route does: the reply is refused, shown as text that came but was not used, and nothing is sent
again. An empty reply is named as empty, not as a decline.

**Why this priority**: every verb caller loses the cut-off signal today and has to guess from the text.

**Independent Test**: replay the synthetic `max_tokens.jsonl` and `empty_result.jsonl` streams through the fake Claude Code
program into the verb transport and the verb panel tests.

**Acceptance Scenarios**:

1. **Given** a max_tokens stream holding a whole chart, **When** Create receives it, **Then** the verb result is not ok, its
   code is `route.cli.reply_cut_off`, the stop reason `max_tokens` is carried, and Apply stays disabled.
2. **Given** an empty success stream, **When** any verb receives it, **Then** the code is `route.cli.reply_empty`, the panel
   shows the "did not complete" message with that code, and no text starting "The AI declined" is shown.
3. **Given** a max_tokens stream with half an answer, **When** Ask receives it, **Then** the answer is shown only as text that
   came with a failed call, never as a complete answer.
4. **Given** a success stream with no stop reason, **When** Ask receives it, **Then** the answer is shown with the notice
   that Claude Code did not report whether the answer is complete.

---

### User Story 3 - The call record and the stream reader say how a reply ended (Priority: P2)

Anyone reading the studio's Claude Code call record can tell a cut-off, empty or unreported ending from a normal one, and
the stream reader no longer invents an end-of-turn stop.

**Independent Test**: parse `no_stop_reason.jsonl`, `max_tokens.jsonl` and `empty_result.jsonl`; check the parsed response
and the studio call record fields.

**Acceptance Scenarios**:

1. **Given** `no_stop_reason.jsonl`, **When** it is parsed, **Then** the reply is ok, the stop reason is "not reported", the
   raw stop reason is empty and the inferred flag is set.
2. **Given** `empty_result.jsonl`, **When** it is parsed, **Then** the reply fails as `cli.empty_reply`, not retryable.
3. **Given** a max_tokens studio call, **When** its record is written, **Then** the record holds `stop_reason`
   `max_tokens`, `stop_reason_inferred` false and `failure_code` `route.cli.reply_cut_off`.

---

### User Story 4 - Repair, the factory and role loops refuse what they cannot see is whole (Priority: P2)

A Proof E repair block that came back shorter than the block sent, with no reported ending, is refused. A factory song with no
reported ending and no END OF SONG line is held as truncated. A role tool loop accepts a text answer with no reported ending
only as its own shape check allows.

**Independent Test**: the Proof E repair script with a cut `repair_industrial.txt`, the factory run check with a cut chart and
no stop reason, the role tool-use check with a no-stop-reason answer.

**Acceptance Scenarios**:

1. **Given** a repair reply with no reported ending whose block is shorter than the block sent, **When** the repair checks it,
   **Then** the attempt is refused as `chart.repair.reply_cut_off` and the draft head is unchanged.
2. **Given** a factory reply with no reported ending whose chart lacks END OF SONG, **When** it is classified, **Then** its
   class is `truncated` and its state `held`.
3. **Given** a role tool-loop turn with no reported ending and text but no tool calls, **When** the loop reads it, **Then** the
   text is the answer (as with end_turn) and the role's own parse decides; with tool calls it fails as `tool.protocol`.

### Edge Cases

- Text that is only spaces or line ends counts as empty.
- An empty reply stopped at max_tokens or the context window is a cut reply, not an empty one: the provider keeps it ok with its
  stop reason (FR-002, FR-003), the verb route refuses it as `route.cli.reply_cut_off` and the factory holds it as `truncated`.
- A max_tokens reply that still ends with END OF SONG is refused on the verb route (the API route's rule) but is held, not
  failed, in the factory (unchanged factory rule).
- A context-window stop is treated like max_tokens on the verb route.
- A Proof E write with ordinary reader errors but an END OF SONG line still goes to repair (unchanged).
- A reply cut at the limit that still parses as strict JSON (the Proof E brief) is refused by the transport before parsing.
- A stop reason reported only on the last assistant line (not the result line) is used as reported, not as inferred.
- Cancel, Offline and Local-only stops keep their current codes and are not reclassified.

## Requirements *(mandatory)*

### Functional Requirements

Owner texts: every new or changed sentence a person sees is marked **(waits for the owner's yes)** and listed in the
"Owner texts" section. No text sent to the AI changes.

- **FR-001**: The Claude Code stream reader MUST NOT invent an end-of-turn stop. When neither the result line nor the last
  assistant message reports a stop reason, the parsed reply's stop reason is "not reported", its raw stop reason is empty and
  the inferred flag is set. Plant P1: restore the end_turn default → `inferredStopReason` (test_claude_cli_stream) red.
- **FR-002**: A Claude Code success result with empty or whitespace-only text and no tool calls MUST be a failure with code
  `cli.empty_reply`, not retryable, its usage kept, unless its stop reason is max_tokens or the context window: an empty reply
  cut at a limit stays an ok reply with that stop reason (FR-003), so the factory keeps holding it as `truncated`
  (`factory_truncated_empty.jsonl`, `cli.factory_cli_route`) and the verb route refuses it as cut off (FR-004). Plant P2: drop
  the empty check → new `emptyResult` (test_claude_cli_stream) red.
- **FR-003**: The stream reader MUST keep a max_tokens or context-window stop as a stop reason on an ok reply (no provider-level
  failure), so the factory and role classifications stay as they are. Plant P3: turn max_tokens into a provider failure in the
  reader → new `maxTokensKept` (test_claude_cli_stream: `max_tokens.jsonl` parses ok with stop reason max_tokens) red.
- **FR-004**: The Claude Code verb transport MUST refuse an ok reply stopped at max_tokens or at the context window: not ok,
  code `route.cli.reply_cut_off`, failure text the API route's sentence **(reused sentence in a new place; waits for the owner's
  yes)**, the text kept only as text that came with a failed call (shown, never applied). The verb result MUST carry the raw
  stop reason and the inferred flag. Plant P4: remove the mapping → new `cliCutOffReplyNotUsed` (test_verb_reply_kept) red.
- **FR-005**: The verb transport MUST report a `cli.empty_reply` failure as code `route.cli.reply_empty` with the text T2
  **(waits for the owner's yes)**; the verb panel shows its existing "did not complete" message with that code and never "The AI
  declined" for an empty reply. Plant P5: let the empty reply through as ok "" → new `cliEmptyReplyNotDeclined`
  (test_verb_reply_kept) red.
- **FR-006**: The studio Claude Code call record MUST hold `stop_reason` (raw, "" when not reported), `stop_reason_inferred`,
  and `failure_code` `route.cli.reply_cut_off` for a cut reply and `cli.empty_reply` for an empty one. The reply file is kept as
  today. Plant P6: drop the new fields → new record checks in test_claude_cli_studio_route red.
- **FR-007**: The Proof E writer MUST refuse a reply whose song is cut off before the draft commit and before any repair. A song
  is cut off when it has no END OF SONG line or its reading stopped with a fatal error. Other reader errors go to repair as today.
  The refusal has: outcome `cut_off`, code
  `proof_e.reply_cut_off`, message T3 **(waits for the owner's yes)**, no commit, no repair send, nothing resent. Plant P7: remove
  the check → new `cutOffWriteNeverOnDraft` (test_proof_e_flow) red, including its no-stop-reason case.
- **FR-008**: Proof E repair MUST refuse a reply block, when Claude Code did not report how the reply ended, whose length (in ticks,
  read in the run's dialect) is shorter than the block sent. Both lengths are counted the same way from the rows as written: a
  note or step whose pitch the reader refuses still counts its written length, so a sent block that holds the error being
  repaired (for example `M A4 4 Q4 4 r 8`) has a length: code `chart.repair.reply_cut_off`, message T4 **(waits for the owner's yes)**, draft head
  unchanged, no further send beyond what the person confirms. The repair transport result MUST say whether the stop reason was
  reported. Plant P8: skip the check → new `cutRepairBlockRefused` (test_proof_e_flow) red.
- **FR-009**: Ask over Claude Code MUST show an answer with no reported ending together with the notice T5 **(waits for the
  owner's yes)**; a cut-off answer is covered by FR-004. Plant P9: drop the notice → new `askNoStopReasonMarked`
  (test_verb_reply_kept) red.
- **FR-010**: The song factory MUST classify an ok reply whose Claude Code stream reported no ending, and whose text has no END OF SONG line, as
  `truncated` / `held`, with the next-step text T6 **(waits for the owner's yes)**. Plant P10: drop the rule → new no-stop-reason
  cut-chart case in `factory_run_check` red.
- **FR-011**: The provider tool loop MUST treat a turn with no reported ending like end_turn when it has no tool calls, and fail
  it as `tool.protocol` when it has tool calls. The final turn without tools (sent when the tool budget is spent) MUST also accept
  an answer with no reported ending like end_turn, instead of `tool.final_turn_invalid` (malformed). Plant P11: remove the case
  in the turn loop → new no-stop-reason case in `role_tool_use_check` red. Plant P11b: remove it from the final-turn check → new
  no-stop-reason final-turn case in `role_tool_use_check` red.
- **FR-012**: None of the outcomes above MAY lead to an automatic resend or a switch to another provider or route: each refused
  reply is followed by no send that the person did not confirm. Plant P12: make the Proof E dispatcher resend once on
  `route.cli.reply_cut_off` → new `cutOffWriteNotResent` (test_verb_reply_kept, the Proof E panel over the fake Claude Code
  program, program starts: 1) red.
- **FR-013**: No new copy of reply text MAY be stored: the call record and run records hold only hashes and codes for a cut or
  empty reply; the files kept today stay the only stored text (the reply file, and for a failed send the stream file of MG-4067;
  raw transcripts stay opt-in). Plant P13: write the reply text into the call record → the record check in
  test_claude_cli_studio_route red.

### Key Entities

- **Stop reason**: end_turn, max_tokens, context window, tool use, refusal or "not reported"; with its raw text and an inferred flag.
- **Verb send result**: adds the raw stop reason and the inferred flag.
- **Studio Claude Code call record** (`mg.studio_cli_call/1`): adds `stop_reason` and `stop_reason_inferred`.
- **Repair dispatch**: adds whether the stop reason was reported.
- **Synthetic stream fixtures**: `max_tokens.jsonl`, `empty_result.jsonl` and `no_stop_success.jsonl` (copies of `success.jsonl`
  with a changed stop reason or text, written by hand) beside `no_stop_reason.jsonl`.

## Owner texts (each waits for the owner's yes)

- T1 (FR-004, reused from the API route): "the AI reply was cut at the output limit and was not used; nothing was sent again"
- T2 (FR-005): "the AI reply was empty; nothing was used and nothing was sent again"
- T3 (FR-007): "the reply's song is cut off (no END OF SONG line, or its reading stopped); nothing was kept on the draft and nothing was sent again"
- T4 (FR-008): "the repair block is shorter than the block sent and Claude Code did not report how the reply ended; it was not applied"
- T5 (FR-009): "Claude Code did not report whether this answer is complete."
- T6 (FR-010): "Claude Code did not report how the reply ended and the song has no END OF SONG line; read what came, then factory rerun --cell N"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 cut-off Proof E songs reach a draft branch across the planted cut, max_tokens and no-stop-reason replies (3 of 3 refused).
- **SC-002**: 0 repair sends follow a refused Proof E write (send count stays 1).
- **SC-003**: 4 of 4 verbs refuse a max_tokens reply and name an empty reply as empty; 0 "The AI declined" texts for an empty reply.
- **SC-004**: 100% of studio Claude Code call records carry a stop reason field and an inferred flag.
- **SC-005**: each of the 14 plants (P1-P13 and P11b) turns its named test red, and every test is green without the plant.
- **SC-006**: 0 automatic resends and 0 provider switches across all new tests.

## Assumptions

- The R174 rulings decide the placement of each check. The ledger acceptance asks the CLI route to pass replies through the
  API route's response normalising step; that step would fail a context-window stop and an empty max_tokens reply at the
  provider and so change the factory's held/truncated classes. The spec gives the CLI route the same refusals at the verb
  route instead (FR-004, FR-005) and keeps max_tokens as a stop reason at the provider (FR-003). Lead decision, reversible;
  the acceptance wording needs a wording note.
- The fixtures are synthetic and replayed by the existing fake Claude Code program; no live provider and no paid log is read.
- The API route's own empty-reply label is out of scope (only the Claude Code route is changed here).
