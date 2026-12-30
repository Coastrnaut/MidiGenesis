# Feature Specification: A batch stops when a reply shows a wrong login or an unknown fault (MG-5006)

**Feature Branch**: `fix/mg-4858-refused-limits`
**Created**: 2026-12-26
**Status**: Draft
**Input**: MG-5006, ruling 360: a song batch stops after a reply that shows that the session was not isolated, or that Claude Code used an API key instead of the subscription. Lead, 2026-12-25: the reply is kept, the message says why and what the person can do, and a failure that the program does not know stops the batch too.

## Clarifications

### Session 2026-12-26 (autonomous run, careful defaults)

- Q: Does an answer from another model than the plan names stop the batch? → A: Yes. The next song asks for the same model of the same login.
- Q: Is the failed song sent again by itself when the batch is started again? → A: No. It was paid for or may have been; only `factory rerun` sends it.
- Q: A call that ended for another reason (time limit, continued answer, too much output, safety stop) also shows an API key, an open session or another model. Which counts? → A: The login, the session or the model. Only a pause because the network mode was changed keeps its own code.
- Q: Where is the text of the answer kept? → A: In the attempt's folder as `reply-1.txt` and so on, named in the record, never as a song.
- Q: A line of the output cannot be read. What do the other lines count for? → A: Everything they show about the login, the session, the model or a limit counts first. Only without such a finding is it "not readable", a failure of that song. When the line that names the login is the one that cannot be read, the login is unknown, and unknown is never taken for the subscription: the batch stops.
- Q: Claude Code names a kind of error that this program does not know. Does the batch go on? → A: No, it stops at once (FR-003).
- Q: What about an error during the run, an output without a result, no output at all, or a line that cannot be read? → A: One is taken as that song's failure; the same one twice in a row stops the batch with `factory.repeated_error`.

### Session 2026-12-29 (ruling 524)

- Q: On the API route a server fault (`http.5xx`) stopped the batch as a failure that no rule names. Is that meant? → A: No. It proves nothing about the login, so it fails that one song as before, the batch goes on, and nothing is sent again by itself. The stop of this feature is for a wrong or unproven login and for failures that nobody knows.

## User Scenarios & Testing *(mandatory)*

Today such a song is marked as failed and the next one is sent. Whatever caused it is still there, so every further song can meet the same fault: paid from an API key the person did not choose, or made with plugins, hooks or tools that the plan excludes.

### User Story 1 - A wrong login or an open session stops the batch (Priority: P1)

A person starts a batch of songs on their Claude subscription. The first reply shows that Claude Code used an API key, or that the session loaded a plugin, a hook, an MCP server or a tool that the plan does not allow. No further song is sent.

**Why this priority**: it is about money and about what was sent to whom.

**Independent Test**: a batch of two songs with a stand-in for Claude Code whose first reply shows the fault: one start, not two.

**Acceptance Scenarios**:

1. **Given** a batch of two songs, one at a time, **When** the first reply shows that an API key was used, **Then** the batch stops with exit 5 and `factory.api_key_source`, and the second song is not started.
2. **Given** the same batch, **When** the first reply shows a session that was not isolated, **Then** the batch stops with exit 5 and `factory.isolation_void`, and the second song is not started.
3. **Given** either stop, **Then** the message names the song, says what was found, that the answer is kept and is not used as a song, what the person can change, and how to go on.
4. **Given** either stop, **Then** the whole output and the text of the answer are in the folder of that attempt, and the song's record names the text files.
5. **Given** either stop, **When** a person starts the batch again, **Then** only the songs that were not sent are sent; the stopped one is sent again only by `factory rerun`.
6. **Given** an output with one line that cannot be read, **When** another line shows an API key, a plugin, a hook, a server or a tool, **Then** the batch stops as in scenarios 1 and 2. The same holds for a single send in the studio: the message names the key or the session, not the unreadable line alone.
7. **Given** an output whose line about the session and its login cannot be read, **Then** the batch stops with `factory.isolation_void`.
8. **Given** three songs, two at a time, **When** the first reply shows an API key while the second song still runs, **Then** the third song is never started, also when the reading of the usage after the first song takes long.
9. **Given** a session with a plugin that also used an API key, **Then** the message names both and says that the answer may have been charged to the key.

### User Story 2 - An unknown failure stops the batch (Priority: P1)

A failure comes back that the program has no rule for. It does not send the next song on a guess.

**Why this priority**: a later Claude Code or a new check can bring codes that nobody thought of here.

**Independent Test**: a batch of two songs whose first ends with a code that no rule names: one send.

**Acceptance Scenarios**:

1. **Given** a batch of two songs, **When** the first ends with a code that no rule names, **Then** the batch stops with exit 5 and `factory.unknown_failure`, and the message names the code and what it said.
2. **Given** a batch of two songs, **When** the first answer comes from another model than the plan names, **Then** the batch stops with exit 5 and `factory.model_swap`, and the message says so. The same holds when that call passed its time limit, wrote too much, was continued, or was stopped by the model's safety check.
3. **Given** a batch, **When** a song ends with a failure that concerns that song alone (FR-004), **Then** the batch goes on as before.
4. **Given** a batch of two songs, **When** the first ends with an error of a kind that Claude Code names and this program does not know, **Then** the batch stops with `factory.unknown_failure` and the message names that kind.
5. **Given** a batch of three songs, **When** two in a row end with the same error during the run, both without a result, both without any output, or both with a line that cannot be read, **Then** the third is not started and the code is `factory.repeated_error`. (MG-5076)
6. **Given** a program that cannot be started, **Then** the message says that nothing was sent for that song and does not speak of paying again.
7. **Given** a mixed batch with one song planned for model A and one for model B, **When** every answer comes from A, **Then** the first counts and the second ends as `cli.model_swap`.
8. **Given** a run of an earlier version whose record says "another model", **When** it is read, started again or that song is sent again by the person, **Then** nothing is refused because of that record, and it stays as it is.

### Edge Cases

- The call passed its time limit, or was ended because the answer was continued, or the model's safety check stopped it, and the output shows an API key or an open session: the login or session counts, and the message names both. Another model counts in the same way.
- Several songs at a time: those already started run to their end and are recorded; no new one starts.
- The answer holds no text: the message says that no text came; nothing is invented.
- The run folder does not take a file: the stop for an unsaved reply (`factory.reply_unsaved`) keeps its own code; both stop the batch, and the message also says what the reply showed.
- The run has stopped for another reason when a second song shows a fault of this feature: the first code stays, and the message says what the second song showed.
- The network mode is changed to Offline or Local only while a song runs, and that song had used an API key: the batch pauses as before, and the message names the key too.
- The program ends between the reply and the stop: the next start judges the stored output (`stream.jsonl`) by the same rules before it sends anything, also with several songs at a time, for a rerun and for an interleave (FR-013). A last line that was cut off is left out. When nothing whole came, or no fault shows, the song is uncertain as before.
- `events.log` can't be read at the next start, or is gone: MG-4833 refuses that start first (`factory.record_unreadable`, FR-020 there), names the file and sends nothing. Once the file is back or the plan is approved again, the next start tells the stop of FR-013. The start after it sends the songs that are left; after an approval without the file, a song without a folder is not sent again in this plan (MG-4833).
- Two batches in two programs do not tell each other: the stop belongs to the batch whose answer showed the fault.
- The output is larger than 64 MiB: the part before that size is read for the login, the session and the model.
- An interleave of several runs stops as a whole, as for every other stop.
- A run that had only paused is stopped by such a reply: the stricter counts.
- The same error result, unknown to the rules, twice in a row (`factory.repeated_error`): as before.
- `--wait-for-reset`: there is nothing to wait for; the batch stops.
- A failure that ended before anything was sent, for example a program that cannot be started: the batch stops, and the message does not claim that an answer came.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a reply that shows that the session was not isolated (`cli.isolation_void`, every rule of it), the batch MUST NOT start another song.
- **FR-002**: After a reply that shows that Claude Code used an API key source (`cli.api_key_source`), the batch MUST NOT start another song.
- **FR-003**: After any other failure, the batch MUST NOT start another song unless a rule names that failure as one that pauses, is waited for, or concerns one song only. A dollar budget that Claude Code reached is such a failure; its run code is `factory.max_budget`.
- **FR-004**: The failures that concern one song only are: a refusal by the model or its safety check; an answer that is cut off, continued, empty or not readable; a call that passed its time limit; the turn limit; an output that is too large; a request that is too long; on the API route a fault of the server (HTTP status 500 to 599, whatever its code says; ruling 524); and Claude Code's own error result, error during the run, output without a result, no output, or a line that cannot be read (each with the rule for the same one twice in a row, FR-011). They MUST be handled as before, unless the same output shows a fault of FR-001 or FR-002 or an answer from another model than the plan names. An error of a kind that Claude Code names and this program does not know is not one of them: it stops the batch (FR-003).
- **FR-005**: The complete output MUST stay in the attempt's folder. Each text of the answer MUST be stored there as a readable file that the record names (`stopped_text`). It MUST NOT be stored or offered as a song: the record gets no reply checksum, and no command accepts it.
- **FR-006**: The message MUST name the song, what was found, what the person can do and how to go on, by contracts/stop-messages.md. After an API key was used it MUST say that the answer may have been charged to that key. It MUST NOT show a key or any part of one. When nothing was started, the message MUST say so and MUST NOT speak of paying again.
- **FR-007**: The song keeps the state "failed" and its own code. It is never sent again by itself.
- **FR-008**: Every other pause, stop and wait keeps its code, exit and wording.
- **FR-009**: "Another model" MUST mean an answer of a model other than the one approved for that song; in a mixed batch each song is compared with its own plan. These are not another model: Claude Code's own error text inside an answer (it names no real model), which is that song's failure, or a usage limit when the text names one; and a model that only the usage summary of the result lists, which stays a note in the record. A record of an earlier version that carries the label "another model" MUST NOT stop reading the run, starting it again or a rerun, and is not rewritten.
- **FR-010**: A line of the output that cannot be read MUST NOT hide what the other lines show about the login, the session, the model or a limit. When the line about the session and its login cannot be read or does not name the login, that MUST count as a fault of FR-001 or FR-002. This holds for a batch and for a single send.
- **FR-011** (this is MG-5076, which has no folder of its own): The same error during the run, output without a result, missing output, or output with a line that cannot be read (whatever the line says and where it stands), twice in a row MUST stop the batch with `factory.repeated_error`, as for the same error result.
- **FR-012**: The stop MUST be in force before the usage is read after the song and before its record is finished, so that no other job starts a song meanwhile.

- **FR-013**: When the program ended between such an answer and the stop, the next start of that run MUST judge the stored output by the rules of the live answer and MUST stop before its first send (except when MG-4833 refuses that start first; see Edge Cases), with the code of the live stop and its message, which names the kept text and says that the fault is from an earlier start. An output that can't be read MUST be named as that, with its folder. The message MUST be stored before the run is marked as ended, and when `recovery.json` or `events.log` can't be used, so that the stop comes again, the message MUST name that file. It MUST NOT rewrite the attempt's record. An interleave MUST ask all its runs before its first position. Each such fault stops one start: once a run has ended with that message, the next start sends the songs that are left.

### Key Entities

- **Song failure**: the code a song ended with, and whether it concerns that song, the login or the whole batch.
- **Attempt record**: names the failure, the kept text files and the next step.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a batch of two songs whose first reply shows either fault, exactly one call is started. The same for a code that no rule names and for an answer from another model.
- **SC-002**: The text of that answer can be read from the attempt's folder afterwards, letter for letter.
- **SC-003**: The message alone is enough to know the song, the reason and the next step, without opening a file.
- **SC-005**: With three songs, two at a time, and a fault in the first reply, exactly two calls are started.
- **SC-006**: With a stored output that shows an API key, an open session or another model and no outcome beside it, the next start sends no song, and the one after it sends every song that was not sent.
- **SC-004**: Batches with failures of single songs send as many songs as before.

## Assumptions

- An answer from another model than the plan names is taken as a fault of the login or the plan, not of the song: the next song asks for the same model. Before, the batch went on; this is a changed behaviour of a passed feature (MG-3909, MG-1329 keep how such an answer is recorded).
- One rule for a change of model, in two parts that never both apply to one answer. **This feature** owns the answer that is refused (`cli.model_swap`): a model other than the fixed one of the plan, a model outside the family of a short name such as "opus", or two models in one answer. The batch stops, the text is kept, the song failed; `factory run` goes on with the songs that were not sent, `factory rerun` sends this one again. **MG-3909** owns the answer that is accepted under a short name while the model behind that name changed since the song before (`factory.model.resolved_changed`): the song counts, the batch pauses, and it goes on only after a new `factory consent`; MG-3909 also owns `model-resolved.json` and its two codes. An answer that is refused never changes that record.
- The studio's own send window sends one request at a time and shows its refusal itself. Only FR-010 changes what it says: an API key or an open session is named although a line could not be read.
- Stopping the batch loses nothing: songs that were not sent stay open, and starting it again goes on with them.
- The new wording is a default for the owner to confirm. It asks for no consent.
