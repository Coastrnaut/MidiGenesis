# Feature Specification: Ctrl+C ends a song factory run without losing a paid answer

**Feature Branch**: `feat/mg-4848-cli-loops-stop`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4848 (MONEY; lead's briefs of 2026-12-25). The autonomy loop, the batch campaign and the pairwise judge have no Ctrl+C handler
and no stop file. After a stop no further request may go out, the answer in flight is stored or named as uncertain, the money booked for it
stays booked, and starting again sends nothing twice. Check first what happens today, and build only what is missing.

## What was found by reading (branch at 7ee47362d5, nothing run)

**The three named loops can't send a paid request from a command today.**

| Loop | Where it was read | What it can send |
|---|---|---|
| Autonomy loop | `studio auto run`, src/cli/studio/studio_auto.cpp | `--provider` takes only `offline` and `mock`; Claude is refused with `orch.auto.provider_refused`. It has `studio auto stop` |
| Pairwise judge | `judge flip`, src/cli/judge_cli.cpp | recorded or mock verdicts on songs held in memory; no model is contacted and nothing is stored |
| Batch campaign | src/orchestration/batch_campaign.cpp | no command and no window starts it; only tests do. It writes each request down before it is sent and never repeats one without a result |

The other command that contacts a model is `studio critique s5a`: one request to a local model, free, never repeated.

**The paid sends of the command line are those of the song factory**: `factory run`, `factory rerun` and `factory interleave` in
`midigenesis_ws`, through Claude Code (src/cli_ws/factory_host.cpp, src/ai/factory/factory_run.cpp).

What a plain Ctrl+C does there today:

- Windows: the key reaches the factory and Claude Code at once. Both end. The song that was being written is lost, although it is paid for;
  parts of it may be in the attempt's stream file.
- Linux and macOS: the key ends the factory only. Claude Code goes on by itself, and nobody receives its answer.
- The attempt stays on record. `factory status` and the next start call it uncertain, and only `factory rerun` sends it again. So nothing is
  sent twice and the booking stays. **What is missing is the answer, and a word to the person.**
- Nothing at the start of a run says how to stop it.
- Closing the console window does the same as Ctrl+C.

**Known limit**: `mg_real_run`, the engineering tool for paid test runs, holds no stop key. Its approval and its stops belong to MG-4538.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One Ctrl+C stops after the song that is being written (Priority: P1)

A person runs a batch of songs in a console and presses Ctrl+C. The song that is being written is finished and stored, no further song starts,
and the command says so.

**Why this priority**: today this key throws away a song that is paid for.

**Independent Test**: start a run of three songs with a stand-in for Claude Code, press Ctrl+C during song 1, let the stand-in answer.

**Acceptance Scenarios**:

1. **Given** a run whose song 1 is being written, **When** the person presses Ctrl+C once, **Then** the command says at once that no further
   song starts, that it waits for the song under way, and how to end at once; song 1 is stored as delivered, songs 2 and 3 are not sent, and
   the command ends with the exit code of a stopped run.
2. **Given** the same run after it ended, **When** the person starts the same command again, **Then** songs 2 and 3 are sent once each and
   song 1 is not sent again. No mark has to be removed first.
3. **Given** a run that waits (for a usage reset, for a quiet machine, or between two tries of a usage reading), **When** the person presses
   Ctrl+C, **Then** the command ends within 5 seconds and nothing is sent.
4. **Given** an interleave of several runs, **When** the person presses Ctrl+C, **Then** the song under way is finished and no run of the
   interleave starts another one.

---

### User Story 2 - A second Ctrl+C, or closing the window, ends at once (Priority: P1)

A person can't wait for the song under way and presses Ctrl+C again, or closes the window. The run and Claude Code end, and the record says that
the song may have been charged.

**Why this priority**: a song can take many minutes, and the person must be able to leave without the record becoming untrue.

**Independent Test**: as above, press Ctrl+C twice while the stand-in never answers; look at the record and start again.

**Acceptance Scenarios**:

1. **Given** a song under way after one Ctrl+C, **When** the person presses it again, **Then** the command and Claude Code end within
   10 seconds, and the song is recorded as uncertain (it may have been charged), never as not sent.
2. **Given** a song under way, **When** the console window is closed, **Then** the same holds.
3. **Given** a run that ended so, **When** the same command is started again, **Then** the uncertain song is not sent; the songs without an
   attempt are. Only `factory rerun` sends the uncertain song again.
4. **Given** a whole answer had arrived when the run was ended, **Then** the answer is stored and counts as the result.
5. **Given** the only or the last song of a run, a song of an interleave, or a rerun, **When** it is ended so, **Then** the command ends as a stopped
   run as well.
6. **Given** Claude Code ends by itself at that moment without its result line, **Then** the song is uncertain, whatever its exit code was.

---

### User Story 3 - The start says how to stop (Priority: P2)

A person starts a run and reads how to stop it.

**Why this priority**: a key that nobody knows of helps nobody; the run itself is right without the text.

**Independent Test**: start a run and read the first lines.

**Acceptance Scenarios**:

1. **Given** a run that can cost, **When** it starts, **Then** the first lines say what one Ctrl+C does, what two do, and, for a run in one
   folder, that `factory stop` does the first from another window.

### Edge Cases

- Ctrl+C before the first song: nothing is sent.
- Ctrl+C while the usage is read or Claude Code is asked for its version: that question is finished, and no song starts after it.
- Ctrl+C after the last song: every song is done, so the run ends as it would have. A press while the last song is under way ends a stopped run.
- A key that is held down: one press.
- Nobody reads the output any more, as in `| tee log`, where the key ends `tee` too: the song under way is still finished and stored.
- SIGTERM, the closing of the terminal, a logoff or a shutdown: like closing the window. When two of them come together, the second changes nothing.
- A third press, or a run that hasn't ended 8 seconds after the second: the command ends at once, with Claude Code and all it started. The
  attempt stays on record as it was before the send, and the next look calls it uncertain.
- Several songs at once (`--jobs`): all that are under way are finished; the text gives no number.
- Windows ends every program of a closed window after a short time. If the record can't be finished in that time, the attempt stays on
  record as it was before the send, and the next look calls it uncertain, as today.
- A run started with `--detach` has no console. Ctrl+C doesn't reach it; `factory stop` does.
- A run on Linux or macOS that was told to ignore the closing of its terminal goes on ignoring it.
- Stop marks of a folder keep their meaning. Ctrl+C sets no mark.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The first Ctrl+C during `factory run`, `factory rerun` and `factory interleave` MUST have the effect of Stop: no further song
  starts, each song under way is finished and stored.
- **FR-002**: Ctrl+C MUST NOT reach Claude Code or any other program that the run started.
- **FR-003**: At the first Ctrl+C the command MUST say within 1 second that no further song starts, that songs under way are finished, and that a
  second Ctrl+C ends at once.
- **FR-004**: A second Ctrl+C, Ctrl+Break or closing the console MUST end the run and every program it started, and all that those
  started, also when Claude Code is only being asked for its version, its options or its usage. The same holds when the command ends at
  once, at a third press or 8 seconds after the second. At the second press the command MUST say that it ends now and what
  becomes of a song under way.
- **FR-005**: A song that is ended so MUST be recorded as uncertain with the note that it may have been charged. What decides is whether its
  whole answer came, not how Claude Code ended. If its request never left, the
  record MUST say that nothing was sent. A whole answer that had arrived MUST be kept as the result.
- **FR-006**: Every wait of the run MUST end within 5 seconds after the first Ctrl+C. A question to Claude Code that is under way (its
  version, its usage) isn't a wait: it is finished, and no song starts after it.
- **FR-007**: Starting the same `factory run` or `factory interleave` again MUST send only songs that have no attempt. The same `factory rerun` sends its
  song again, since that is what it was asked for; its last line MUST say so. Ctrl+C MUST leave no mark that has to be removed.
- **FR-008**: A run that can cost MUST say at its start how to stop it, on the error channel, so that the output for programs is unchanged.
- **FR-009**: The booking of a song that was ended MUST stay: an uncertain song counts against the caps as one that was sent.
- **FR-010**: The end of a run stopped by Ctrl+C MUST say what the same command does next: a run or an interleave goes on with the
  songs that have no attempt yet, and only `factory rerun` sends an uncertain or refused one; a rerun sends its song again, which may be
  charged again.
- **FR-012**: Presses less than a second apart MUST count as one. SIGTERM MUST count as closing the terminal, and a second signal of that kind MUST
  NOT count as a further press.
- **FR-013**: Every command that the key stopped MUST end with the exit code of a stopped run.
- **FR-011**: The spec MUST state for each of the three named loops what it can send today. A later change that lets one of them send a paid
  request needs this stop first.

### Key Entities

- **Stop request**: made by Ctrl+C, by a studio window (MG-4852) or by the STOP mark; one rule for all.
- **Attempt**: one sending of one song; its state is delivered, held, refused, failed or uncertain.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After one Ctrl+C during song 1 of 3: 1 song sent, 1 stored; after starting again 3 sent in all.
- **SC-002**: After two: 1 song sent and uncertain; after starting again song 1 is sent 0 more times.
- **SC-003**: After two, no program started by the run is alive 10 seconds later.
- **SC-004**: A waiting run ends within 5 seconds after one Ctrl+C, with 0 songs sent.
- **SC-006**: With a cap that has room for one song, an ended song leaves room for 0 more.
- **SC-005**: The tests fail when each of these is put back, one at a time: no handling of the key, Claude Code reached by the key, an ended
  song recorded as failed, a wait that doesn't look at the stop, a second press that isn't seen, a start that says nothing, an answer
  without a result line taken for a failure, a question that ends without the programs it started, a held key counted as two presses, a second
  closing counted as a third press, no time limit, and an ended only song that isn't called a stop.

## Assumptions

- The stop request of MG-4852 is used as it is; this feature adds the key and the closing of the console.
- The three named loops stay as they are. A Ctrl+C handler for a loop that can't cost anything isn't built.
- Out of scope: the studio's windows (MG-4749, MG-4850, MG-4852), and the Revision request panel and the connection check of Provider
  Studio, which send one request each and are described in the report.
