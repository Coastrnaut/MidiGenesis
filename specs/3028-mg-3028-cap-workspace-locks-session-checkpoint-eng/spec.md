# Feature Specification: Cancel keeps the last playable section and the missing coverage (MG-3028)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3028: "New capability workspace-locks: session-checkpoint. Cancel keeps last playable section and missing coverage; planted run where it does not hold (test must reject)." One acceptance sentence (AC-1, source row CX013-0311).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: How does the caller request a cancel? → A: Through a cancel check the caller supplies (asked before every part starts, like the time limit); none supplied = never cancelled, so existing callers are unchanged (FR-001, FR-005).
- Q: What is the cancel of the compose tool? → A: The protocol's own one: the client's `notifications/cancelled` for the
  running request. The host answers one message at a time, so between two parts it reads what has already arrived, without
  waiting; every other message keeps its turn. The protocol says that a cancelled request should get no answer and that a
  client should ignore one that comes. The answer is sent all the same: it is the only place where the drafts and the missing
  parts are named (FR-006).
- Q: What if the cancel comes after the last part, before the review? → A: Every part is there, but the review was cancelled:
  the answer says so, and the exit code isn't 0 (FR-006).
- Q: And when the cancel comes after the review has begun? → A: The same: the song is whole and stays, with the review rounds that were
  kept. The review stops before its next round. The answer says that the review was cancelled and how many rounds ran, and the exit code is
  that of every cancelled compose (FR-004, FR-006). Decided on 2026-12-31 after an outside reading; before, such a run ended as "composed".
- Q: Can a part with nothing to write be missing? → A: No. When its track rests in those bars, no stop makes it missing, and it doesn't keep
  a section from being complete (FR-003).
- Q: Is the cancel record a new kind of report entry or the time-stop entry? → A: A separate cancel entry with the same shape as the time stop, so time-stop reports keep their bytes and readers can tell the two apart (FR-003, FR-005).
- Q: Which parts are "missing"? → A: The parts that were not written because of the cancel (recorded as cancelled); parts refused for other reasons (conflict, failed) are not part of the cancel's missing list and keep their own outcome (FR-003).
- Q: Does "complete section" count parts refused for other reasons? → A: No: a section with any part not merged is not complete, whatever the reason, as in the time stop (FR-003).

### Session 2026-12-31 (checked against today's code while taking the feature over)

- Q: Does a part that was already sent still get its repair after the cancel? → A: Yes: it was paid for, and without the repair
  it could be lost. It finishes with the repairs it is allowed; nothing new starts (FR-001).
- Q: Parts are written on several threads: who asks the cancel check? → A: One at a time, and never again once it has answered
  yes (FR-001).
- Q: What does a second Ctrl+C do? → A: It ends the program at once (at the latest after 8 seconds), as in a factory batch. The parts that are
  finished are stored already and stay in the drafts; the list of the missing parts isn't printed then (FR-006, FR-008). Two presses within a second count as one. This command composes offline
  and nearly always answers within that second, so its second press has no test of its own; the key is the one of the factory batch, whose
  test presses it twice (`cli.factory_stop_key`), and what a program ended at work leaves behind is tested by `cli.compose_stop_kill`.
- Q: Can a person cancel with this? → A: With Ctrl+C in `midigenesis_ws compose` and with the cancel of the compose tool. Both are
  built in this feature (ruling 580; FR-006, FR-007). The studio window has no compose of this kind.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cancel a compose and keep what is playable (Priority: P1)

The musician starts composing a whole song and cancels it halfway. The compose stops before the next part (no part is cut off
mid-write), every part already written stays on the draft, and the report names the last playable section: the last section
whose every part was written. The musician can play that much and continue later.

**Why this priority**: "cancel keeps last playable section" of the acceptance sentence.

**Independent Test**: A planted compose cancelled near its end, when some sections have every part and others don't: the draft holds
exactly the parts written before the cancel, and the report names exactly the sections whose every part is written and the highest of them as
the last playable one. A planted report naming another section is rejected.

**Acceptance Scenarios**:

1. **Given** a compose in progress, **When** the person cancels, **Then** no part starts after the cancel, the parts already written stay on the draft, and the report gives the complete sections and the last playable section.
2. **Given** a cancel before any section is complete, **When** the report is read, **Then** it says no section is playable yet and still lists what was written.
3. **Given** every part is written and the review has begun, **When** the person cancels, **Then** no further round starts, the whole song and the kept rounds stay, and the answer says that the compose was cancelled during the review and how many rounds ran.
4. **Given** a compose of the command, **When** the person presses Ctrl+C, **Then** the answer begins with the cancel, names the draft, the last complete section and every missing part, and the exit code is 5.
5. **Given** a compose of the tool, **When** the client cancels that request, **Then** the answer says the same, and the client's other messages are answered after it in the order in which they came; a cancel for another request changes nothing.

---

### User Story 2 - See what is missing after a cancel (Priority: P1)

After the cancel the report lists the missing coverage: for each section that is not complete, the tracks and bars that were
not written, in plan order, so the musician knows what a later compose must still write.

**Why this priority**: "missing coverage" of the acceptance sentence.

**Independent Test**: In the planted cancel, the missing list equals exactly the parts not written (section, track, bars, stage);
a planted report that leaves one out or lists a written part is rejected.

**Acceptance Scenarios**:

1. **Given** a cancelled compose, **When** the report is read, **Then** every part not written appears once in the missing list with its section, track, bars and stage, and no written part appears there.
2. **Given** a cancel, **When** the run ends, **Then** the review stage does not run and the report says it was skipped because of the cancel.

### Edge Cases

- A cancel after the last part is written: the compose is complete and no cancel stop record is made. The cancel check is also asked once before the review stage starts; a cancel there skips the review with the note "the review stage did not run: the compose was cancelled". The review itself is a local, offline loop with no provider call. A cancel after it has begun stops it before its next round (a round that is running finishes); the finished song and the rounds already kept stay, no cancel stop record is made, and the report says that the compose was cancelled during the review and how many of its rounds ran.
- A cancel and a time limit both reached: before each part the cancel is asked first, then the time limit; each part not written is listed once, under the stop that refused it, and both stop records appear when both refused parts (the review note names the time limit when a time stop exists, as now).
- The last playable section is the highest complete one. Parts are written stage by stage, so an earlier section may still have a missing part; the list of complete sections and the missing parts show it.
- A part already in flight when the cancel arrives finishes, with its repairs, and is kept or refused by the usual checks; an uncertain request is not resent.
- A cancel and a failed stage: when the cancel kept a part from being asked for, both are named. When a stage failed and no part was refused by the cancel, the answer names the failure only, not the cancel; the exit code isn't 0 either way, and the finished parts are kept.
- Reports of composes that were not cancelled, including time stops, keep their exact bytes.
- The main version never changes; only the drafts hold the kept parts, and the person approves as now.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The compose MUST accept a cancel check from its caller, asked before every part starts, and, once it is requested, start no further part; parts not started are recorded as cancelled. The check is asked by one thread at a time and not again after it answered yes. A part already sent finishes, with the repairs it is allowed.
- **FR-002** (AC-1): Every part written before the cancel MUST stay on the drafts; the final draft is the last merged draft.
- **FR-003** (AC-1): The report MUST record a cancel stop: a message naming the cancel, the complete sections (every part written or nothing to write) ascending, the last playable section (the highest complete section, absent when none), and the missing coverage (each part not written because of the cancel, and none that wasn't asked for because the AI service declined a request: section, track, first and last bar, stage, key) in plan order.
- **FR-004**: After a cancel that stopped parts the review stage MUST NOT run (a cancel asked before the review starts skips it) and the report MUST say it was skipped because of the cancel. A cancel after the review has begun MUST start no further round, keep the song, and be named in the report. No request is resent.
- **FR-005**: Reports without a cancel (normal, time-stopped) MUST keep their exact bytes; the cancel stop appears in the report's data only when a cancel stopped the compose.
- **FR-006**: Ctrl+C in `midigenesis_ws compose` and the cancel of the compose tool MUST set the cancel check. The answer MUST say that the compose was cancelled, name the draft with the finished parts, the last complete section and every missing part, and MUST NOT read as a complete song when a part is missing; the exit code MUST NOT be 0, also when the cancel came during the review and the song is whole. The text of the tool names the last complete section with its bars, or says that none is complete. A cancel for another request MUST change nothing, and no message of the client may be lost or answered out of its order.
- **FR-007**: The command and the tool MUST also keep and name the drafts when a stage fails (MG-1457), and MUST answer as before when a compose runs to its end, apart from the parts' states of MG-3020.
- **FR-008**: After a cancel, a kill and a reopen, the finished parts MUST be in the draft and nothing MUST be sent twice.

### Key Entities

- **Cancel stop**: message, complete sections, last playable section, missing coverage.
- **Missing part**: section, track, first bar, last bar, stage, part key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted compose cancelled before its 135th of 140 parts, and in one cancelled before the first, the complete sections, the last playable one and the draft are exactly those computed from the parts written before the cancel (test `backlog.mg_3028.ac01_cancel_keeps_last_playable_section`).
- **SC-002**: The missing list equals the unwritten parts exactly, and the review stage did not run (test `backlog.mg_3028.ac01_cancel_lists_missing_coverage`). At every point of a cancel and of a time limit, a part with nothing to write is never in it (test `backlog.mg_3028.parts_with_nothing_to_write`).
- **SC-004**: With a scripted provider, a part whose first answer is unreadable when the cancel comes is repaired and kept, and no other part is asked; with four workers no part listed as missing was ever asked, every other part was, and the check is never asked twice at once or after its yes (test `backlog.mg_3028.ac01_cancel_lets_sent_parts_finish`).
- **SC-005**: The user path through the real program: compose, cancel in the middle, kill, reopen: the finished parts are there with their notes (FR-006, FR-008). The command and the tool compose offline and send nothing, so that no part is asked twice is proven in the library with a counting provider (SC-004). A planted answer that calls the song complete is rejected.
- **SC-003**: Planted false reports (a wrong last playable section, a missing part left out, a written part listed as missing) are rejected in 3 of 3, and the time-stop test still passes unchanged (test `backlog.mg_3028.ac01_planted_cancel_record_rejected`).
- **SC-006**: A cancel at each question of the review ends as cancelled, with the whole song, no missing part and the number of rounds that ran (tests `backlog.mg_3028.ac01_cancel_during_the_review`, and `backlog.mg_3028.ac01_command_cancel` for the exit code and the text).
- **SC-007**: When a later stage fails, the command and the tool keep every finished draft, name the stage, the error and each draft, and the exit code isn't 0 (tests `core.candidate.salvage_plan_on_arrangement_failure` and `backlog.mg_1457.compose_names_kept_drafts`) (FR-007). The tool gives the text of the first of these tests as its error; it has no test of its own for this.
- **SC-008**: Of the messages that a client sends during a compose of the tool, every one is answered once, after the compose and in the order in which they came, and a cancel for another request leaves the compose whole (tests `backlog.mg_3028.tool_input`, `backlog.mg_3028.tool_cancel` and `cli.compose_stop_tool`) (FR-006).

## Assumptions

- "Playable" means complete as the time stop (MG-1631) defines it; the cancel record uses the same rule and the same missing-part shape.
- The caller (CLI, MCP, studio) passes the cancel request; the command and the tool do so in this feature (FR-006).
