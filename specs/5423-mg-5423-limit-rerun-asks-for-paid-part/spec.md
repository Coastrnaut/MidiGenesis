# Feature Specification: factory rerun asks before it pays again for a song that a usage limit stopped (MG-5423)

**Feature Branch**: `feat/unlanded-u6`

**Created**: 2026-12-31

**Status**: Draft

**Input**: "COST. `factory rerun` on the command line sends a song again without asking after a usage limit stopped it past a paid first answer. Without
`--pay-again` nothing is sent, the message names what was already paid for, and the studio and the command line behave alike." Row MG-5423, found while MG-4409 was
built.

**The fault as it is now** (read, not reproduced). A song can take several answers of the AI. When a usage limit stops it after the first one, that answer is already paid
for, or counted against the allowance.

| Where | What happens today |
|---|---|
| the studio's Run page | asks "Send this song again?" since MG-4745, with No as the default, unless the request was refused before any answer |
| `factory rerun --cell N`, both programs | sends the song again at once; the paid part is paid again |
| `factory rerun` for a song without a known end | refuses since MG-4409 and names `--pay-again`; a song stopped by a limit has a known end and isn't covered |

## Clarifications

### Session 2026-12-31

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Ask in the terminal, or refuse? → A: Refuse, as MG-1373 and MG-4409 do. A question would hang a script or a detached start.
- Q: Which option is the yes? → A: `--pay-again`. For the person it is the same question: pay for this song a second time?
- Q: What when nobody can read whether an answer had come (records of older programs)? → A: It refuses too, and says that this can't be read. The studio asks in this case as well.
- Q: And when the limit refused the request before any answer came? → A: No question. Nothing was paid, and this is the usual case after a limit.
- Q: Does the message name files? → A: Yes, the kept texts and the folder of the try, so that the person can look at what they paid for before they decide.
- Q: Does the next step in `factory status` change? → A: No. It already says that sending again uses allowance again (MG-4745), and records keep their bytes.
- Q: May the studio's yes to one question answer another? → A: A yes to any of the studio's questions about a possible second payment counts for this one start of this
  one song. Without a question there is no yes: when the folder has gone on since the page was read, the runner refuses and the next press asks.
- Q: Which exit code? → A: 2, as for every refusal of `factory`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song with a paid part is not sent again unasked (Priority: P1)

A weekly limit stopped song 2 after its first answer. Days later the person, or an assistant who works for them, types `factory rerun --cell 2`. Nothing is sent. The program says
which limit stopped the song, that one answer had come and is already paid for, where its text lies, and which option sends the song all the same.

**Why this priority**: it costs money or allowance, and the person isn't told.

**Independent Test**: a planted run folder with such a song and a stand-in that counts its starts; the command is typed in both programs.

**Acceptance Scenarios**:

1. **Given** a song that a usage limit stopped after an answer, **When** the person types `factory rerun` for it, **Then** the command ends with exit code 2 and the code
   `factory.rerun_paid_part`, nothing was sent, no program was started and no new try exists.
2. **Given** scenario 1, **When** the message is read, **Then** it names the limit, how many answers had come, the kept files with their folder, and `--pay-again`.
3. **Given** a record from which nobody can tell whether an answer had come, **When** the command is typed, **Then** it is refused in the same way and says that this can't be read.
4. **Given** the same songs, **When** the command is typed with `--detach`, **Then** the person gets the refusal at once in the terminal and no runner starts.
5. **Given** such a song, **When** the command is typed with `--pay-again`, **Then** exactly one send goes out as the next try, the first try's files stay as they were, and the
   event log names the song, the stopped try and that the second payment was accepted.

---

### User Story 2 - The studio and the command line behave alike (Priority: P1)

**Why this priority**: two rules for the same payment drift apart, as they did here.

**Independent Test**: the Run page with a planted song and an injected answer.

**Acceptance Scenarios**:

1. **Given** a song with a paid part on the Run page, **When** the person says yes to "Send this song again?", **Then** exactly one send goes out and no second question or refusal
   follows.
2. **Given** a page that asked nothing because the folder changed after its look, **When** the song has a paid part by then, **Then** nothing is sent, the page shows the runner's
   message without the sentence about the option, and the next press asks.

---

### User Story 3 - Everything else starts as before (Priority: P1)

**Why this priority**: a refusal before any answer is the usual end at a limit; a question there would only get in the way.

**Independent Test**: planted songs with each ending, and a batch with a stopped song in it.

**Acceptance Scenarios**:

1. **Given** a song that a limit refused before any answer came, **When** it is rerun without the option, **Then** it is sent exactly once, as today.
2. **Given** held, failed and otherwise refused songs, **When** each is rerun without the option, **Then** each is sent exactly once, as today.
3. **Given** a batch with a stopped song and songs that were not tried, **When** `factory run` is started, **Then** it sends only the untried ones, with the same exit code and words.

### Edge Cases

- The answer of the song is stored and complete: `factory.reply_stored` (MG-1373) answers first; the song needs no second send.
- The record is lost, or Claude's safety check stopped the song: those refusals come first, and `--pay-again` doesn't lift them.
- An old record that carries another code: it counts as stopped by a limit when `factory status` says so (MG-4745), so the two never disagree.
- Answers had come, but without any song text: the message gives their number and names no file.
- The option is given and the start fails before the send: nothing was sent, no acceptance is written, and the next start needs the option again.
- The option on a song that needs no yes: it changes nothing, and no acceptance is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A rerun of a song whose last try was stopped by a usage limit after at least one answer, or when it can't be read whether one had come, MUST be refused with the code
  `factory.rerun_paid_part` unless the person accepted a second payment. Nothing is sent, no program is started, no try is added.
- **FR-002**: The message MUST name the limit, the number of answers that had come (or that this can't be read), that this part is already paid for or counted against the allowance, the
  kept files with the folder of the try when there are any, and that nothing was sent now. The command line MUST add how `--pay-again` sends the song again.
- **FR-003**: With `--pay-again` the song MUST be sent exactly once, as its next try with the planned text. All other checks hold as before.
- **FR-004**: The studio, `midigenesis` and `midigenesis_ws` (also with `--detach`) MUST decide by one rule. It is checked before any program starts and again after the folder was
  taken over.
- **FR-005**: The studio's yes MUST be passed on, so that one yes gives one send. The words of the studio's question stay.
- **FR-006**: A song that was refused before any answer came, and held, failed and otherwise refused songs, MUST be rerun as before.
- **FR-007**: `factory run` and `factory interleave` MUST behave as before in every way.
- **FR-008**: The accepted second payment MUST be written into the run's event log with song, stopped try and new try.
- **FR-009**: `rerun --dry-run` of such a song MUST say that the real start needs the option.
- **FR-010**: The help of `factory` and docs/cli/README.md MUST describe the refusal and the option.

### Key Entities

- **Paid part**: the answers that had come before a usage limit stopped the song. Their number is on record, or can be read from the kept output, or is unknown.
- **Acceptance**: the option typed in one command, or the yes on the studio's page; valid for one rerun of one song.

## Success Criteria *(mandatory)*

- **SC-001**: A song with a paid part, or one where this is unknown, typed without the option: 0 sends, 0 program starts, 0 new tries, in both programs and with `--detach`.
- **SC-002**: With the option, and after the studio's yes: exactly 1 send.
- **SC-003**: A song refused before any answer: exactly 1 send without the option.
- **SC-004**: Whoever reads only the message can say which limit it was, how many answers were paid for and where they lie.
- **SC-005**: Each planted fault below turns the test named for it red.

| Requirement | Test on the person's way | Planted fault |
|---|---|---|
| FR-001, FR-004 | the command typed in both programs on a planted folder | the check left out of the shared runner |
| FR-001 | a record without the number of answers | "not known" taken as "none" |
| FR-002 | the words of the refusal | the message of a song without a known end |
| FR-004 | the runner called with a folder that changes between the two looks | the second look left out |
| FR-005 | the studio's yes on a planted song | the yes not passed on |
| FR-006 | a song refused before any answer | every song with a usage limit refused |
| FR-008 | the event log after the option | the line left out |

## Assumptions

- MG-4745 (the limit is on record) and MG-4409 (the option and the place of the check) are on the same branch and land with it or before it.
- "Paid for" also means used up from a subscription's allowance; the message says so.
- Music is told before it uses a program with this change, together with the note on MG-4409.

## Out of scope and neighbours

- The words of the advice in `factory status` and of the studio's question (MG-4745) stay.
- Whether the kept part can be continued instead of sent again isn't decided here.
