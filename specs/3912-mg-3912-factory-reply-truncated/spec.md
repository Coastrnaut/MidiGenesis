# Feature Specification: Factory reply cut off or continued at the output limit (MG-3912)

**Feature Branch**: `feat/factory-reset-and-config-dir` (spec directory `3912-mg-3912-factory-reply-truncated`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3912 (lead brief 2026-12-22): "Factory: a reply cut off at the output limit is held, never counted as
a finished song". Today the factory counts every reply with text as finished. A song that stopped in the middle because
the model reached its output limit then looks like a good song. This matters more now, because the highest effort setting
is about to be used and leaves less room for the song.

**Extension** (lead brief 2026-12-22, after a real record was read): a reply that reaches the limit does not always end the
run. Claude Code then adds a message of its own ("Output token limit hit. Resume directly…", marked `isSynthetic`), and the
model writes a second reply. In the record that was read, the first reply spent all 128,000 output tokens on thinking, the
second held the song, and the result line said `end_turn`, 2 turns and 251,204 output tokens. The factory called it a normal
finish. Such a song needs its own class, and the second request must not be spent unplanned. Owner decision 364 adds one
explicit arm setting that allows it.

**Second extension** (lead brief 2026-12-22, afternoon): the song record import and `factory post` read `reply.txt` and never
looked at the join. One song of a real batch was built from its second half and marked as a first pass. Every reader must use
the text that the runner chose. Also, after the last continuation Claude Code can end with an error result that says that the
output limit was exceeded (public report anthropics/claude-code#69434); that ending is a cut-off reply, never a finished one.

## What already exists (MG-3668, MG-3689)

- Every attempt gets a class, a state, a code and a next action. A reply with text is class `ok`, state `replied`; a model
  refusal is `held`; an empty reply is class `malformed`, state `failed`, code `factory.empty_reply`.
- The attempt record already stores the final stop reason. A reply in several turns is joined when the join is clear, else
  the cell is held.
- A held cell is never sent again by `factory run`; only `factory rerun --cell N` makes a new attempt.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, conservative and reversible default (lead decision).

- Q: Is a reply of only spaces or line ends a reply with text? → A: Yes for storing it (the bytes are kept), and it is held either way.
- Q: Does a cut-off reply stop or pause the whole run? → A: No. The other songs go on; the held song is shown in the counts and in the list of songs that need a person.
- Q: Which bench state does a cut-off attempt get? → A: `stopped` (started and not finished), so it is never counted as done.
- Q: Can a normal run hold more than one assistant message? → A: Yes. Claude Code writes one line per content block, so a
  reply with thinking and text gives two lines with the same message id. Replies are counted by message id, never by line.
- Q: Which text of a continued song is the song? → A: The result line repeats only the last reply, so `reply.txt` alone can
  start in the middle of a line. The song is the text of all replies in order, unless the last reply starts it again
  (FR-014). It is joined only when that needs no guess (FR-013); else the cell is held, also with the setting.
- Q: Is a line that was cut in two joined? → A: Not for a continued reply. Whether the next reply goes on in the same line or
  begins a new one cannot be read from the bytes, so it would be a guess.
- Q: Can such a song still be used? → A: Yes, when a person reads the seam and accepts it. The acceptance is a file of its own; the
  record of the attempt stays as the runner wrote it, and the run's counts keep the cell as held.
- Q: How is a repeated or lost bar found without a guess? → A: By the BAR lines. The numbers of a pattern must go up, so a bar
  that comes again is held, unless it is the last bar and nothing in it differs (FR-028). A gap counts
  only at a seam, and not in a pattern that is copied from another one, because that one may leave bars out.
- Q: What does `allow_continuation: false` mean? → A: It is refused. Leaving the setting out is the one way to say no, so the
  same plan never has two hashes.
- Q: Does the setting work for the other routes? → A: No. Only Claude Code continues by itself; other routes refuse it.

- Q: What does the song folder's `reply.txt` hold after an import? → A: The whole song text that the runner chose, because
  `factory post` is run on that file. The raw last reply is kept beside it as `reply-last.txt`.
- Q: Can an import use the raw reply when the joined text is missing or changed? → A: No. It is refused with its own code.
- Q: What happens to songs that were imported before? → A: They are not changed. They must be imported again into a new folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cut-off song is not taken for a finished one (Priority: P1)

A person runs a batch at high effort. One reply stops in the middle at the output limit. The batch shows that song as held
and says why and what to do; the other songs go on.

**Why this priority**: a half song counted as finished spoils every later step without a sign.

**Independent Test**: a planted stand-in answers with text and stop reason `max_tokens`; the cell is held.

**Acceptance Scenarios**:

1. **Given** a reply with text whose final stop reason is the output limit, **When** it is recorded, **Then** the cell is
   held with code `factory.reply_truncated`, the text and the stop reason are stored, and the next action names
   `factory rerun --cell N`.
2. **Given** a reply without text whose final stop reason is the output limit, **When** it is recorded, **Then** the cell
   is held with the same code and no reply text is stored.
3. **Given** a held cut-off cell, **When** the person runs the batch again, **Then** the cell is not sent; **When** they run
   `factory rerun --cell N`, **Then** exactly one new attempt is made.

### User Story 2 - Finished replies are unchanged (Priority: P1)

**Why this priority**: past and running batches must stay comparable.

**Independent Test**: the existing factory tests pass; a planted reply in two lines of one message is
replied.

**Acceptance Scenarios**:

1. **Given** a reply whose thinking and text arrive as two lines with one message id, **When** it is recorded, **Then** it
   is replied as before.
2. **Given** a one-reply answer with stop reason `end_turn`, **When** it is recorded, **Then** its record has the same fields and
   values as before.

### User Story 3 - An unplanned second request is stopped and held (Priority: P1)

A song uses its whole output limit for thinking. Claude Code starts a second request by itself. The factory ends its own
Claude Code process at once and holds the song.

**Why this priority**: each such song costs a second request of up to the same size and passes as a normal one.

**Independent Test**: the stand-in plays a first reply with thinking only, the synthetic message and, seconds later, a
complete second reply. It notes in a file when it starts the second reply.

**Acceptance Scenarios**:

1. **Given** an arm without the setting, **When** the synthetic message appears, **Then** the factory ends the process it
   started and that process's children, the note of the second reply is never written, the cell is held with
   `factory.cli_continued`, and nothing is sent again.
2. **Given** a stream that was read only after it was complete, with 2 turns or more output tokens than the arm's
   `max_tokens`, **When** it is recorded, **Then** the cell is held with the same code, although its last stop reason is
   `end_turn`.
3. **Given** a held continued cell, **When** the person runs the batch again, **Then** the cell is not sent.

### User Story 4 - A person allows continuation (Priority: P2)

**Why this priority**: songs at the highest effort may need a second reply (owner decision 364).

**Independent Test**: the same streams with `"allow_continuation": true` in the arm.

**Acceptance Scenarios**:

1. **Given** the setting, **When** the plan is made and approved, **Then** both show it, and the plan hash differs from the
   plan without it; an arm without it keeps its old hash.
2. **Given** the setting and a first reply with thinking only, **When** the second reply ends with `end_turn`, **Then** the
   run is not ended, the cell is replied, and its record holds the number of turns and that continuation was allowed.
3. **Given** the setting and a song split at a line end, **When** it is recorded, **Then** the cell is replied and
   `joined.txt` holds the whole song.
4. **Given** the setting and a song split inside a line, with a bar repeated or lost at the seam, **When** it is recorded, **Then**
   the cell is held with `factory.seam_unresolved`.
5. **Given** the setting and a second reply that starts the song again, **When** it is a whole song, **Then** it is the song and
   the first text is set aside; **When** it is not whole, **Then** the cell is held.
6. **Given** the setting and a last reply that is cut off too, **When** it is recorded, **Then** the cell is held with
   `factory.reply_truncated`.
7. **Given** an arm with effort `max` and without the setting, **When** it is planned or run dry, **Then** a warning names the result and
   the line to add, and the plan is made with the same bytes and the same hash as without the warning.

### User Story 5 - Later steps use the whole song (Priority: P1)

**Why this priority**: a song that was built from its second half looks finished and spoils every later number.

**Independent Test**: a planted two-part song is imported and posted; the chart equals the joined text.

**Acceptance Scenarios**:

1. **Given** a replied cell with a resolved join, **When** it is imported or posted, **Then** the text of `joined.txt` is used
   after its sha256 was checked, and the song is not marked as a first pass.
2. **Given** a join that is not resolved, a missing `joined.txt` or a wrong sha256, **When** the cell is imported, posted or
   opened in the studio, **Then** it is refused with `factory.joined_unresolved`, `factory.joined_missing` or
   `factory.joined_mismatch`, and nothing is written.
3. **Given** a cell without a join, **When** it is imported, **Then** the song folder is byte for byte as before.
4. **Given** an error result that says that the output limit was exceeded, **When** it is recorded, **Then** the cell is failed
   with `factory.reply_limit_reached`, the record names the number of replies, the output tokens and whether text came, the text
   is kept and not built, and the next action names a lower effort and no rerun.
5. **Given** a reply text that cannot be stored, **When** the cell is recorded, **Then** it is held with
   `factory.reply_unsaved`, never replied.
6. **Given** a join that was held, **When** a person accepts it with their name and the sha256 of the shown text, **Then** the
   import, the post and the studio use that text; with another sha256 nothing is written.
7. **Given** a song that was joined at a line end, **When** it is imported, posted or opened in the studio, **Then** a warning says
   "joined at a line end after line N of joined.txt, not yet accepted by a person"; a song in one reply gives no warning.

### Edge Cases

- Claude Code writes an error of its own as an assistant message under the model name `<synthetic>`: it is no model and no reply. Any
  other name that is not the pinned one is a model swap, also in a stream that has a `<synthetic>` message.
- A usage limit that Claude Code reports under `<synthetic>` is now read as a usage limit and stops the run; before, it was taken for a
  model swap.

- Claude Code can have sent its second request in the moment before it is ended; ending it keeps the rest from being spent.
- The process ends by itself in the same moment as the synthetic message is read: the stream is complete, and the facts in
  it hold the cell (Story 3, scenario 2).
- A continued run that ends in an error of its own (usage limit, wrong model, timeout): the class of that error stays, because
  it can stop the run.
- The stream gives no stop reason and only a first count of tokens for each reply (Claude Code 2.1.355): the record says that
  they were not given; the total of the result line is kept.
- The model's context window is full (`model_context_window_exceeded`): the reply is cut off too and is held in the same way.
- Several turns of which the last one is cut off: held; the last turn is stored as the reply, the number of turns is
  recorded and the turns are not joined.
- Claude Code reports another error result instead of a cut-off reply: the class of that error stays as it is today.
- No stop reason reported: as today (read as `end_turn`, marked as inferred in the stream record).
- A cut-off attempt is offered to the song record import: it is refused, because it is not an ok result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reply without a failure whose final stop reason is `max_tokens` or `model_context_window_exceeded` MUST get
  class `truncated`, state `held` and code `factory.reply_truncated`, with or without text. The run MUST go on.
- **FR-002**: The attempt record MUST keep the stop reason. When there is text it MUST be stored as `reply.txt` with its
  sha256 and turn count in the record; without text neither is written. The turns MUST NOT be joined.
- **FR-003**: The next action MUST say that the reply was cut off and name `factory rerun --cell N`. The cell MUST NOT be
  sent again by `factory run`, a resume or an interleave.
- **FR-004**: A cut-off attempt MUST NOT count as delivered in the run's arm envelope, as `done` in its bench part (it is `stopped`), or as an
  ok result in a song record; the import MUST refuse it and say why.
- **FR-005**: For a one-reply answer only the final stop reason decides. A one-reply answer with any other stop reason MUST be
  classed and recorded exactly as before.
- **FR-006**: `docs/cli/README.md` MUST name the class, the code and what to do.
- **FR-007**: Tests MUST use the planted stand-in only and cover: cut off with text, cut off without text, continued to
  `end_turn`, one reply in two lines, and every scenario of Stories 3 and 4. They MUST fail for a build that reads only the
  final stop reason. The planted streams MUST NOT hold text of a real song.
- **FR-008**: A Claude Code answer MUST be taken as continued when at least one of these holds: the stream has a user message
  marked `isSynthetic`; the result line gives more than 1 turn; more output tokens are reported than the arm's
  `max_tokens`; the stream has replies with more than one message id; a reply stopped at the limit although the last stop
  reason is another one.
- **FR-009**: Without the setting a continued answer MUST get class `continued`, state `held`, code `factory.cli_continued`
  and a next action that names `factory rerun --cell N`. FR-003 and FR-004 hold for it. A model refusal keeps its class.
- **FR-010**: Without the setting the factory MUST end the Claude Code process that it started, and that process's children,
  as soon as it reads the synthetic message. It MUST end no other process, and the arguments of the call MUST stay the same.
- **FR-011**: The record of a continued answer MUST hold: what showed the continuation, the number of turns and the output
  tokens when given, whether the factory ended the process, whether continuation was allowed, and for each reply its stop
  reason and output tokens when the stream gives them and whether it held text. The whole stream and the last text that came
  MUST be kept. Records of other answers MUST NOT get new fields.
- **FR-012**: An arm of the Claude Code route MAY hold `"allow_continuation": true`. `factory plan`, `factory consent` and the
  plan of a batch sentence MUST show it. It MUST be part of the arm label and plan hash when set. Any other value, and the
  setting on another route, MUST be refused. An arm without it MUST keep its label and plan hash.
- **FR-013** (changed by amendments/001.md): With the setting the process MUST NOT be ended for a continuation. The cell is replied only when the last reply
  is complete (FR-001) and the song needs no guess: one reply holds text; or the last reply starts the song again from its
  header and is a whole song (FR-014); or the next text repeats the end of the one before as FR-028 allows; or the text before ends with a line
  end and the next one begins with a chart line. Any other case MUST be held with `factory.seam_unresolved`. For a split inside
  a line the message MUST show that line, joined exactly, with the seam marked.
- **FR-022**: After a join the BAR numbers of each pattern MUST go up, with no repeat and no step back (research's ruling of 2026-12-22);
  a repeated bar that FR-028 joins once is no repeat. A bar that is missing at a seam MUST hold the cell, unless the
  pattern is copied from another one. The last bars of a pattern count as missing at a seam when its last BAR number is below its
  BARS number. A pattern need not start at bar 1. The check MUST NOT look for gaps elsewhere.
- **FR-028** (changed by amendments/002.md): Research's ruling of 2026-12-22, 15:45 (it counted 209 songs): M, G, S and A lines are bars one after the other, so the same whole line
  twice means two bars. When the last line before the cut is such a whole line and comes again, the cell MUST be held. Lines that come
  again are joined once only when: (a) the last line before the cut is not whole and is the beginning of the line that follows; or (b)
  they are whole lines of another kind (drum, N and section lines add no notes the second time); or (c) they are the last bar before
  the cut, written again right after it with the same number, and the first copy is the same as the second or exactly its beginning.
  Then the second copy stays. More than one bar again, or a bar with another line in it, MUST be held. The lines that were taken out
  MUST be in the record and in the warning of FR-021; the raw replies stay as they came. This holds for every join by the runner.
- **FR-029**: Lead 2026-12-22 (a real case, w2094 cell 1): when the text before a seam ends in a whole drum line (a lane name and a
  grid with as many bars and steps as the nearest lane line before it in the same pattern) and the next text begins with a drum lane
  name followed by a grid, the join MUST add the missing line break, as a line-end seam whose warning names the added break. The same
  pair cut inside a grid (the last grid shorter than its neighbour) stays a join inside the line.
- **FR-030**: After every join by the runner, the joined text MUST be read as a chart of the run's dialect (funk or industrial;
  for mixed, as either; a cell list run without a dialect, `unknown`, names no dialect to read against and is not read). When the reader finds an error on a line, the cell MUST be held with factory.seam_unresolved and
  the reader's line and reason in the note, never resolved; the note MUST say whether that line is at a seam (the seam's line or
  one beside it) or away from every seam (the model's own text). Every reply stays stored as it came and nothing is sent again.
  Song-level remarks (such as a missing END OF SONG line) do not hold a join.
- **FR-023**: A person MUST be able to accept a join that was held, or one that was joined inside a line or at a line end. The text is all replies
  put together exactly; when the runner joined them itself and took a repeat out (FR-028) or added a line break (FR-029, MG-4182), it is
  the runner's `joined.txt`, and the lines that were taken out are shown and stay in the acceptance. The person sees every seam first and gives their name and the sha256 of that text. The acceptance MUST be
  stored apart from the attempt's record, which MUST NOT change, and only once. Later steps then use the accepted text.
- **FR-024**: Records MUST name the line of each seam, the number of texts and the number of turns; the attempt, its bench part, the
  outcome in the run envelope, the song's header and the index note MUST say that the song came in several replies.
- **FR-014**: A last reply that begins with the song header MUST NOT be added to earlier text. When it ends with the end line of
  the song it MUST be used alone and the record MUST name the earlier replies as set aside; else the cell MUST be held.
- **FR-015**: The record of every continued answer MUST name the rule that was used, and the text of every reply MUST be kept in
  a file of its own.

- **FR-016**: `factory record from-cell`, the import of an attempt, `factory post` on an attempt's reply and the studio's "open"
  MUST use the text that the runner chose: `joined.txt` when the record says joined and resolved, else `reply.txt`. The
  sha256 in the record MUST be checked first. `reply.txt` MUST NOT replace a joined text silently.
- **FR-017**: An unresolved join, a missing `joined.txt` and a wrong sha256 MUST be refused with `factory.joined_unresolved`,
  `factory.joined_missing` and `factory.joined_mismatch`. Nothing is written.
- **FR-018**: A song that was joined or continued MUST NOT be marked as a first pass, also when it was imported first. The
  song record's header and result event MUST name this; those of other songs MUST NOT get new fields.
- **FR-021**: A song whose record says that it was joined inside a line MUST be imported with a visible warning that names the
  line and says "not yet accepted by a person"; the song record MUST keep the warning. A song that was joined at a line end MUST get the
  same kind of warning, because a line that is lost there shows in no count: it names the line after which the texts were joined. When
  that line cannot be found for certain, the warning quotes the text of the line and gives no number. `factory post` on the attempt's
  reply or on the imported text and the studio's "open" MUST show the same words. A repeat at the seam MUST get
  a warning that shows the lines that were taken out; an older record, which does not hold them, says that a bar can be missing. A song in one reply gets no warning. The words MUST tell who accepted the join: "not yet
  accepted by a person" for a record without the check of FR-022; "accepted by the BAR rule, not by a person" for one that passed it;
  "accepted by NAME" after FR-023. The BAR rule sees a lost bar; it does not see another lost line.
- **FR-019**: An error result whose text says that the output token maximum was exceeded MUST get class `limit_reached`, state `failed`
  and code `factory.reply_limit_reached`. The record MUST name the number of replies, the output tokens when given and whether text
  came. Claude Code's own error message MUST NOT count as a reply or a turn and MUST NOT be saved as one; its words stay in the record
  only as the reason (`limit_reached.message`). The text of the last reply that has text MUST be kept. The next action MUST name a lower effort and MUST NOT offer a rerun.
  On an arm without `allow_continuation`, a continued answer that ends with this error MUST be held as `continued`, also when
  Claude Code reached the error before the factory could end the call; the record keeps `limit_reached`.
- **FR-025**: The model name `<synthetic>` MUST NOT count for the check of the pinned model, nor as a served model. Every other name that
  differs from the pinned model MUST give `cli.model_swap` as before.
- **FR-026**: `factory post` MUST refuse the reply text of an attempt of class `limit_reached`, `truncated` or `continued` with
  `factory.reply_incomplete`.
- **FR-027**: `factory plan`, `factory ask`, every dry run (also of an interleave) and the studio's two plan views MUST warn, in the same
  words, when the arm is a
  Claude Code arm with effort `max` and without the setting: what will happen at the first cut, and which line to add. The warning
  MUST NOT refuse the plan or change a default, a request, `run.json` or the plan hash.
- **FR-020**: When `reply.txt` or `joined.txt` cannot be written, the cell MUST be `held` with `factory.reply_unsaved` and
  MUST NOT count as finished. (MG-3930 adds the rest: the text in the record and the stop of the run.)

### Key Entities

- **Continued attempt**: an attempt with class `continued`, or an allowed one with class `ok`, and its `continuation` block.
- **Cut-off attempt**: an attempt with class `truncated`, its stop reason, and its partial text when there is any.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted cut-off replies are held; 0 are counted as finished songs.
- **SC-002**: 0 cut-off cells are sent again without `factory rerun`.
- **SC-003**: Every earlier factory test passes unchanged, except the ones that planted a two-turn Claude Code stream as a
  normal reply.
- **SC-004**: 100% of planted continued answers are held without the setting, and the stand-in never starts its second reply.
- **SC-005**: Labels and plan hashes of arms without the setting are the same as before.

- **SC-006**: 100% of planted joined songs give a chart that equals the joined text; a build that reads `reply.txt` fails the
  test.
- **SC-007**: 100% of planted joins with a lost bar at the seam, or with a bar that comes again with other lines, or with a whole M line that comes again, are held; the last bar written again with the same lines is there once; a planted pattern that is copied from another one
  and starts at a later bar is joined.

## Assumptions

Lead decisions (reversible):

- The planted limit error follows the public report. Eleven real streams of 2026-12-22 have the same wording; the planted stream
  with four replies has their shape and none of their text.
- A cut-off reply without text changes from failed (`factory.empty_reply`) to held, because the reason is known.
- Earlier runs are not re-read: a record written before this feature keeps its class, also when its reply was continued or its limit
  error was called a model swap. A corrected reason beside it would need every stream to be read, so no view shows one.
- There is no limit on the number of continuations: Claude Code 2.1.355 stops by itself after the first reply and three more.
- The mock route has no Claude Code stream. Its two-turn replies are joined as before (MG-3689), so that rule stays tested.
- Studio sends and experiment lanes with Claude Code are not changed. They are not the factory and keep no song batch.
- The output limit is part of the approved plan, so a higher limit is a new arm; the feature does not raise it by itself.
