# Feature Specification: factory rerun asks before it sends an uncertain song again (MG-4409)

**Feature Branch**: `feat/mg-4409-rerun-asks`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "COST. `factory rerun --cell N` starts at once, also for a song that may already have been paid for, although the guide promises a
confirmation. The studio asks since MG-3914. The default is to refuse." Ledger row MG-4409 (research, 2026-12-23, RP-283 FA-09).

**The fault as it is now** (read, not reproduced). A song of a batch is *uncertain* when its send began and nobody knows how it ended: the runner
died, the time limit ended the call, the connection broke, or Offline was chosen while the call ran. The first try may have been answered and paid.

| Where | What happens today |
|---|---|
| `factory rerun --cell N`, `src/cli/factory_batch_cli.cpp:555-582` | takes the number and starts the run; it never looks at the song's state |
| the shared runner, `src/ai/factory/factory_run.cpp:902-906` | refuses only an unknown song and a song without a try; an uncertain song becomes work like any other |
| the comment at `src/ai/factory/factory_run.cpp:285-286` | says "a rerun asks first", which is true only in the studio |
| the studio's page, `src/gui/factory_run_page.cpp:425-428` | asks "Rerun an uncertain cell?" since MG-3914, with No as the default |
| `docs/guides/troubleshooting.md:53` | "An uncertain request is retried only by you, after you confirm the possible duplicate charge" |

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Does the command ask a question in the terminal, or refuse? → A: It refuses and names the option that accepts the risk. A question would hang a
  script or a detached start; a refusal ends at once and is the same for a person and a script.
- Q: What is the option called? → A: `--accept-uncertain`, beside `accept-join` and `accept-retry`. (Replaced on 2026-12-31: `--pay-again`, see below.)
- Q: Where is the check? → A: In the shared runner, so `midigenesis`, `midigenesis_ws` and the studio cannot differ. The studio hands over the
  person's yes to its own question; it asks no second one.
- Q: Which try decides when a song has several? → A: The last one, as in the studio's table. A person who accepted the risk for try 1 and whose
  try 2 was refused before it left the computer has not used that yes; try 3 starts as for any refused song.
- Q: What does the option do on a song that is not uncertain? → A: Nothing. The rerun goes on as today, and no acceptance is recorded.
- Q: And on `factory run`, `plan`, `interleave` or `status`? → A: It is refused as wrong use. `run` and `interleave` never send a song twice, so there is nothing to
  accept, and a batch must not carry a blanket yes.
- Q: What does `rerun --dry-run` do for an uncertain song? → A: It shows the text as today, sends nothing, and adds one line that says the real start
  needs the option.
- Q: Must the person name the try whose risk they accept? → A: No. One command is one send, and the message before it named the song. The event log names the try.
- Q: Which exit code? → A: 2, as for every refusal of `factory`; 3 stays "a song is uncertain or failed" after a run.
- Q: Do the "next" lines in the status change? → A: No. They name `factory rerun --cell N`; the refusal then is the question. Records keep their bytes.

### Session 2026-12-31

MG-1373 is on main since this specification was written. It has the option `--pay-again` for a song whose answer is stored, and MG-4833 refuses every rerun of a song whose record is
lost. Each answer is the careful and reversible default.

- Q: One option or two? → A: One, `--pay-again`. For the person both questions are the same: pay for this song a second time? Two options would make them guess which one is meant,
  and a script would soon give both. It isn't in any file, so the name can change until the feature joins.
- Q: A song without a known end whose answer is stored? → A: `factory.reply_stored` of MG-1373 answers, not this refusal: the song needs no second send at all.
- Q: A song whose record can't be read? → A: `factory.safety_stop_unknown` of MG-4833, before this check, and `--pay-again` doesn't lift it: nobody knows whether Claude's safety check
  stopped the song.
- Q: A song that a usage limit stopped after a first answer (MG-4745)? → A: It has a known end, so the command sends it without the option. The studio asks its own question. This is a
  difference between the two; it is written down here and not changed by this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song that may have been paid is not sent again unasked (Priority: P1)

A person, or an assistant who works for them, reads "uncertain ... next: factory rerun --cell 7" and types exactly that. The program sends nothing. It says that song 7
may already have been paid for, that the account should be checked, and which option sends it all the same.

**Why this priority**: the command is what the status line advises, so most people meet the fault by following the advice. It can cost a song twice.

**Independent Test**: a planted run folder with one uncertain song and a stand-in that counts its starts; the command is typed in both programs.

**Acceptance Scenarios**:

1. **Given** song 1 is uncertain, **When** the person types `factory rerun --cell 1`, **Then** the command ends with exit code 2 and the code
   `factory.rerun_uncertain`, the message says that the song may already have been paid for and names `--pay-again`, nothing was sent, no program was started
   and no new try exists.
2. **Given** the same folder, **When** the command is typed in `midigenesis_ws` instead of `midigenesis`, **Then** the answer is the same.
3. **Given** the same, **When** `--detach` is added, **Then** the person gets the refusal at once in the terminal and no runner starts.
4. **Given** song 1 is uncertain, **When** the person types the command with `--pay-again`, **Then** exactly one send goes out, as the next try with
   the same text, and the first try's files stay as they were.
5. **Given** scenario 4, **When** the run folder's event log is read, **Then** it names the song, the uncertain try and that its possible second charge was accepted.

---

### User Story 2 - Everything else starts as before (Priority: P1)

Songs with a known end are rerun without the option, and running batches notice nothing.

**Why this priority**: batches run unattended with many songs; a new refusal in their way would stop paid work.

**Independent Test**: one held, one failed and one refused song in a planted folder, and a batch that meets an uncertain song on its way.

**Acceptance Scenarios**:

1. **Given** a held, a failed and a refused song, **When** each is rerun without the option, **Then** each is sent exactly once, as today.
2. **Given** a song that Claude's safety check stopped, **When** it is rerun with the option, **Then** it is refused with `factory.safety_stop_unchanged`, as today.
3. **Given** a batch with an uncertain song and songs that were not tried, **When** `factory run` is started, attended or not, **Then** it sends the songs
   that were not tried and leaves the uncertain one, with no question and no new exit code.
4. **Given** a live runner that is sending song 1, **When** song 1 is rerun with or without the option, **Then** the answer is
   `factory.runner_busy`, as today.
5. **Given** `factory run ... --pay-again`, **When** it is typed, **Then** it is refused as wrong use and nothing is sent.

---

### User Story 3 - The studio asks once, and its yes counts (Priority: P2)

**Why this priority**: the studio is right today; it must stay right when the check moves into the shared runner.

**Independent Test**: the Run page with an uncertain song and an injected answer.

**Acceptance Scenarios**:

1. **Given** an uncertain song on the Run page, **When** the person says yes to the question, **Then** exactly one send goes out and no second question or refusal follows.
2. **Given** a page whose table still shows "failed" while the folder says uncertain, **When** the person presses Rerun, **Then** nothing is sent, the page
   shows that the song is uncertain, and pressing Rerun again asks the question.

### Edge Cases

- The runner dies between the first look and the start: the check is made again after the folder is taken over, so a send that lost its runner is uncertain
  by then and is refused.
- The record of the try can't be read: refused with `factory.safety_stop_unknown` (MG-4833), with and without the option.
- The answer of the try is stored although its record never ended: `factory.reply_stored` (MG-1373). A stored file that doesn't fit its receipt is no answer; then the song is uncertain.
- A number that is not in the plan, or a song without a try: refused with `factory.rerun`, as today.
- The option is given and the start then fails before the send (no approval, usage limit, QUIET): nothing was sent; the acceptance is recorded only with the try it
  belongs to, so the next start needs the option again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A rerun of a song whose last try is uncertain MUST be refused with the code `factory.rerun_uncertain` unless the person accepted this in the same command.
  Nothing is sent, no program is started, no try is added.
- **FR-002**: The message MUST say, in this order: that the song's last send has no known end and may already have been paid for; that nothing was sent now; to check
  the account; and, on the command line, that `--pay-again` sends it once more and can cost it a second time (the studio asks its own question instead).
- **FR-003**: With `--pay-again` the song MUST be sent exactly once, as its next try with the planned text. All other checks (approval, usage, login, QUIET, safety stop) hold as before.
- **FR-004**: The rule MUST hold in every program that can rerun a song: `midigenesis`, `midigenesis_ws` (also with `--detach` and `--unattended`) and the studio. It is one check, made before
  any program is started and again after the folder was taken over.
- **FR-005**: Held, failed and refused songs MUST be rerun as before, without the option.
- **FR-006**: `--pay-again` MUST be refused as wrong use with every other `factory` command.
- **FR-007**: `factory run` and `factory interleave` MUST behave as before in every way: no question, no new refusal, no new exit code, never a second send.
- **FR-008**: The accepted risk MUST be written into the run folder's event log with song, uncertain try and new try.
- **FR-009**: The studio MUST ask once (the words of MG-3914 stay) and pass the yes on; if the folder says uncertain although the page did not, it MUST send nothing and say so.
- **FR-010**: `rerun --dry-run` of an uncertain song MUST add one line that names the need for the option.
- **FR-011**: The help of `factory` and the guides (docs/cli/README.md, the sections on rerun, uncertain and `cli.network`; docs/guides/troubleshooting.md, "After a crash") MUST
  describe the refusal and the option.

### Key Entities

- **Uncertain song**: a song whose last try has the state uncertain, or began and never ended while no live runner is sending it.
- **Acceptance**: the option typed in one command, or the yes on the studio's page; valid for one rerun of one song.

## Success Criteria *(mandatory)*

- **SC-001**: An uncertain song typed without the option: 0 sends, 0 program starts, 0 new tries, in both programs and with `--detach`.
- **SC-002**: With the option: exactly 1 send, in both programs and from the studio.
- **SC-003**: Held, failed and refused songs: exactly 1 send each without the option.
- **SC-004**: A batch of songs with one uncertain among them ends with the same sends, exit code and records as before this feature.
- **SC-005**: Each planted fault below turns exactly the test named for it red.

| Requirement | Test on the person's way | Planted fault |
|---|---|---|
| FR-001, FR-004 | the command typed in `midigenesis_ws` on a planted folder | the check made only in the command file of `midigenesis` |
| FR-001 | the same with `--detach` | the check made only in the detached runner |
| FR-003 | with the option: the stand-in's count of starts is 1 | the option read but not passed on (0 sends) |
| FR-004 | a runner that disappears after the first look | the second check left out |
| FR-005 | held, failed, refused without the option | the check on every tried song instead of the uncertain one |
| FR-006 | `factory run --pay-again` | the option taken by every command |
| FR-007 | a batch with an uncertain song in it | the check asked in `run` too |
| FR-008 | the event log after an accepted rerun | the entry left out |
| FR-009 | the studio page's yes; the outdated table | the yes not passed on; the page's own state believed |

## Assumptions

- "Paid for" also means used up from a subscription's allowance; the message says "paid for (or counted against your allowance)".
- Before this reaches a program that Music uses, Music is told, because a script that reruns uncertain songs needs the option from then on. It is never changed under a running lane:
  running lanes keep the binaries they started with.
- No approval becomes stale through this feature itself; an approval that names the program's sum is asked again with a new program, as before.

## Out of scope and neighbours

- MG-4397 (text of the approval) and MG-4369 (what makes a song uncertain) are built; their words stay.
- MG-4307 changes how Offline is named at the end of a batch in the same file (`factory_run.cpp`); it does not touch the rerun.
- MG-4316 is about the provider's own batches, not about the song factory.
- `studio song create --abandon-uncertain` already asks in its own way and is not changed.
