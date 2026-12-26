# Feature Specification: A batch stops when a reply shows a wrong login or an unknown fault (MG-5006)

**Feature Branch**: `fix/mg-4858-refused-limits`
**Created**: 2026-12-26
**Status**: Draft
**Input**: MG-5006, ruling 360: a song batch stops after a reply that shows that the session was not isolated, or that Claude Code used an API key instead of the subscription. Lead, 2026-12-25: the reply is kept, the message says why and what the person can do, and a failure that the program does not know stops the batch too.

## Clarifications

### Session 2026-12-26 (autonomous run, careful defaults)

- Q: Does an answer from another model than the plan names stop the batch? → A: Yes. The next song asks for the same model of the same login.
- Q: Is the failed song sent again by itself when the batch is started again? → A: No. It was paid for or may have been; only `factory rerun` sends it.
- Q: A call that ended for another reason (time limit, continued answer, safety stop) also shows an API key or an open session. Which counts? → A: The login or session. Only a pause because the network mode was changed keeps its own code.
- Q: Where is the text of the answer kept? → A: In the attempt's folder as `reply-1.txt` and so on, named in the record, never as a song.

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

### User Story 2 - An unknown failure stops the batch (Priority: P1)

A failure comes back that the program has no rule for. It does not send the next song on a guess.

**Why this priority**: a later Claude Code or a new check can bring codes that nobody thought of here.

**Independent Test**: a batch of two songs whose first ends with a code that no rule names: one send.

**Acceptance Scenarios**:

1. **Given** a batch of two songs, **When** the first ends with a code that no rule names, **Then** the batch stops with exit 5 and `factory.unknown_failure`, and the message names the code and what it said.
2. **Given** a batch of two songs, **When** the first answer comes from another model than the plan names, **Then** the batch stops with exit 5 and `factory.model_swap`, and the message says so.
3. **Given** a batch, **When** a song ends with a failure that concerns that song alone (FR-004), **Then** the batch goes on as before.

### Edge Cases

- The call passed its time limit, or was ended because the answer was continued, or the model's safety check stopped it, and the output shows an API key or an open session: the login or session counts, and the message names both.
- Several songs at a time: those already started run to their end and are recorded; no new one starts.
- The answer holds no text: the message says that no text came; nothing is invented.
- The run folder does not take a file: the stop for an unsaved reply (`factory.reply_unsaved`) keeps its own code; both stop the batch.
- An interleave of several runs stops as a whole, as for every other stop.
- A run that had only paused is stopped by such a reply: the stricter counts.
- The same error, unknown to Claude Code's error rules, twice in a row (`factory.repeated_error`): as before.
- `--wait-for-reset`: there is nothing to wait for; the batch stops.
- A failure that ended before anything was sent, for example a program that cannot be started: the batch stops, and the message does not claim that an answer came.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a reply that shows that the session was not isolated (`cli.isolation_void`, every rule of it), the batch MUST NOT start another song.
- **FR-002**: After a reply that shows that Claude Code used an API key source (`cli.api_key_source`), the batch MUST NOT start another song.
- **FR-003**: After any other failure, the batch MUST NOT start another song unless a rule names that failure as one that pauses, is waited for, or concerns one song only.
- **FR-004**: The failures that concern one song only are: a refusal by the model or its safety check; an answer that is cut off, continued, empty or not readable; a call that passed its time limit; the turn limit; an output that is too large; a request that is too long; and Claude Code's own error result or error during the run (with the rule for the same error twice in a row). They MUST be handled as before, unless the same output shows a fault of FR-001 or FR-002.
- **FR-005**: The complete output MUST stay in the attempt's folder. Each text of the answer MUST be stored there as a readable file that the record names (`stopped_text`). It MUST NOT be stored or offered as a song: the record gets no reply checksum, and no command accepts it.
- **FR-006**: The message MUST name the song, what was found, what the person can do and how to go on, by contracts/stop-messages.md. After an API key was used it MUST say that the answer may have been charged to that key. It MUST NOT show a key or any part of one.
- **FR-007**: The song keeps the state "failed" and its own code. It is never sent again by itself.
- **FR-009**: "Another model" MUST mean an answer of a model other than the one approved for that song; in a mixed batch each song is compared with its own plan. These are not another model: Claude Code's own error text inside an answer (it names no real model), which is that song's failure, or a usage limit when the text names one; and a model that only the usage summary of the result lists, which stays a note in the record. A record of an earlier version that carries the label "another model" MUST NOT stop reading the run, starting it again or a rerun, and is not rewritten.
- **FR-008**: Every other pause, stop and wait keeps its code, exit and wording.

### Key Entities

- **Song failure**: the code a song ended with, and whether it concerns that song, the login or the whole batch.
- **Attempt record**: names the failure, the kept text files and the next step.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a batch of two songs whose first reply shows either fault, exactly one call is started. The same for a code that no rule names and for an answer from another model.
- **SC-002**: The text of that answer can be read from the attempt's folder afterwards, letter for letter.
- **SC-003**: The message alone is enough to know the song, the reason and the next step, without opening a file.
- **SC-004**: Batches with failures of single songs send as many songs as before.

## Assumptions

- An answer from another model than the plan names is taken as a fault of the login or the plan, not of the song: the next song asks for the same model. Before, the batch went on; this is a changed behaviour of a passed feature (MG-3909, MG-1329 keep how such an answer is recorded).
- One rule for a change of model, in two parts that never both apply to one answer. **This feature** owns the answer that is refused (`cli.model_swap`): a model other than the fixed one of the plan, or two models in one answer, also under a short name such as "opus". The batch stops, the text is kept, the song failed; `factory run` goes on with the songs that were not sent, `factory rerun` sends this one again. **MG-3909** owns the answer that is accepted under a short name while the model behind that name changed since the song before (`factory.model.resolved_changed`): the song counts, the batch pauses, and it goes on only after a new `factory consent`; MG-3909 also owns `model-resolved.json` and its two codes. An answer that is refused never changes that record.
- The studio's own send window sends one request at a time and shows its refusal itself; it is not changed here.
- Stopping the batch loses nothing: songs that were not sent stay open, and starting it again goes on with them.
- The new wording is a default for the owner to confirm. It asks for no consent.
