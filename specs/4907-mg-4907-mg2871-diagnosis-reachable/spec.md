# Feature Specification: A person can run the diagnosis of cut-off replies (MG-4907)

**Feature Branch**: `feat/mg-4907-diagnosis` (spec directory `4907-mg-4907-mg2871-diagnosis-reachable`)

**Created**: 2026-12-31

**Status**: Draft

**Input**: User description: "MG-2871 can say for each reply of a model what was delivered, what was cut off and why. Nobody can
run it. A person can now run it with a command on the records of a run, and the research runs (`aisong` and the other runs of
the real validation tool that ask a model) write the same diagnosis into their run records and their result file. It only
reads and adds: nothing is sent, no provider is asked, no booking changes, and records without the diagnosis still open."

## Clarifications

### Session 2026-12-31

Autonomous run: the answers are the writer's defaults, reversible, unless a source is named.

- Q: What is the acceptance? → A (lead, 2026-12-31, closeout/ledger-group-1.tsv, line 11): "AC-1: a person runs the diagnosis of
  MG-2871 on the records of a run with a command and sees, for each reply, its status, cause and the notes that can be
  recovered, and the batch counts. AC-2: the aisong and real_validation runs write the same diagnosis into their run records
  and result.json [planted: a reply cut at the output limit reported as delivered]". It replaces "sees its six splits".
- Q: Which run folders can be read? → A: Two kinds. The folder of a song factory run, because that is the run folder a musician
  has; and the folder of a research run, which has a log of its requests and answers.
- Q: What does the command say about something the record doesn't hold? → A: "unknown" (in the text: "the record does not say").
  An older record doesn't say how long the answer was or how many notes it held. The command never fills this in: a missing
  fact is neither 0 nor "delivered".
- Q: What counts as a note that can be recovered? → A: A whole note entry of the program's answer form (pitch, start and
  duration, all whole numbers) in the text or the tool calls that came. An entry that was itself cut off doesn't count. A reply
  in another form (a chart, plan text) has the count "unknown", never 0.
- Q: What is a request that never left the program, or whose answer nobody knows? → A: Neither is a reply. The command counts
  them apart: "never sent" and "without a known end".
- Q: What is a request whose arrival is uncertain (the connection ended or the time ran out before an answer; Claude Code ended without a
  result)? → A (ruling 589, 2026-12-31): uncertain, never an error reply. It counts as "without a known end", and its log line has the status `unknown`
  and the cause `uncertain`. An answer with an error status is an error reply. The factory
  calls a song failed when Claude Code ended without a result or with an error class that nobody knows (`cli.uncertain`, `cli.unknown_error`); the
  command reads both as without a known end all the same. A batch item that the provider reports as expired or canceled is
  not uncertain: the provider says that it did not process it (MG-2354 FR-006).
- Q: And when the same request is sent again and then answered? → A: It is one answered request, and its first sending is still listed without a
  known end: each sending can be charged by itself.
- Q: What if a factory run has attempts, but its log of starts is lost? → A: As in the factory itself (MG-4833), every planned song without a
  trace counts as possibly sent: "without a known end", not "not sent yet".
- Q: How are repeated requests counted? → A: By the name that the record gives the request (its stored key, or the song number of
  a factory run). A resumed run that asks the same again is one request with two replies.
- Q: When is a complete reply "music that does not validate"? → A: Only when the run's result file says it: the plan was refused
  after a complete answer, or a role fell back offline because its answer was invalid. The last complete reply of that plan or role gets the cause.
- Q: Which song has no plan that can be used? → A: A run whose result file says that its plan failed. A run without a plan step (a
  factory song, a resumed loop) counts as reached as soon as one request was sent. A factory song that was never sent counts as "not sent yet", not as one without a plan.
- Q (from planning): What is an answer that came whole but that the program couldn't read as an answer? → A: `delivered` with the cause
  `invalid_music`, in the text: "the whole answer came, but the program could not use it". A tool loop that ran to its limit has no such cause.
- Q: Do the other parts of MG-2871 belong here? → A: No. Its window, history, planning and listening parts are listed as separate
  entries for the lead (closeout/ledger-group-1-new.tsv).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what each reply of a run delivered (Priority: P1)

A person has a finished or stopped run and wants to know why songs are missing or thin. They run one command on the run folder.
For each reply they read whether the whole answer came, part of it, none, or no usable candidate; what was cut off; why; and how
many notes can be recovered. At the end they read the counts.

**Why this priority**: a reply that ran out of room and one with bad music need different next steps, and today nobody can ask.

**Independent Test**: a planted run folder with one reply of each kind gives the expected line for each and the expected counts.

**Acceptance Scenarios**:

1. **Given** a research run with a reply that was cut off at the output limit and held 3 whole notes, **When** the person runs the
   command, **Then** the line says that part of the answer came, that it was cut off at the output limit and that 3 notes can be recovered.
2. **Given** a reply that used nearly all its output for reasoning and has no text, **Then** the line says that no answer came and
   that the model used its room for reasoning.
3. **Given** a refusal, an error of the service and a reply cut by the context window, **Then** each line names its own cause.
4. **Given** a factory run with a whole reply, a reply cut off at the output limit and a song that was not sent yet, **When** the person runs
   the command on that folder, **Then** the first is whole, the second is in part, and the third is counted as not sent yet.
5. **Given** several run folders, **When** the person names them all in one command, **Then** the counts cover all of them, and a run
   whose plan failed is counted as one without a usable plan, with no roles listed for it.
6. **Given** a folder that is no run folder, **Then** the command says so, ends with an error and writes nothing.
7. **Given** a request that was on its way when the connection ended, **Then** it is no reply line; the counts have one request without a known
   end, a sentence says that it may have been charged, and a line names it: run, role, request and what ended it.
8. **Given** a factory run whose log of starts is lost, **Then** every planned song without a trace is named as a request without a known end, not as not sent yet.
9. **Given** an option named twice, **Then** the command refuses it and reads nothing.
10. **Given** a run whose stored answers hold text and notes, **When** the person runs the command, as text or with `--json`, **Then** no word of an
    answer or a prompt and no note of it appears; the person reads codes, counts and the names of the runs, songs and roles only (FR-008).

### User Story 2 - Older records still open (Priority: P1)

A person runs the command on a run from before this change. It reads, and it says what the record doesn't hold.

**Independent Test**: a planted old log without the new facts gives "unknown" where the length of the answer decides, and the certain cases stay certain.

**Acceptance Scenarios**:

1. **Given** an old record of an answer that was cut off, without its length, **Then** the status is unknown, the cause is the output limit,
   and the count of notes is unknown.
2. **Given** an old record of a refusal or an error, **Then** its status and cause are given as today.
3. **Given** a log whose last line was only half written, **Then** the whole lines are read and the half line is counted as unreadable.

### User Story 3 - Runs keep the diagnosis themselves (Priority: P2)

A researcher opens the result file of a new run and finds the same diagnosis there, without running anything.

**Independent Test**: a run against a stand-in on this computer, with one answer cut off at the output limit, writes the diagnosis on the
line of that answer and in the result file; the result file equals what the command says about the folder.

**Acceptance Scenarios**:

1. **Given** a stand-in answer cut off at the output limit, **When** the run ends, **Then** its line in the log and the result file say
   `delivered_partial` or `no_answer`, never `delivered`.
2. **Given** a resumed run that asked the same request twice, **Then** the result file counts one request and two replies.
3. **Given** any run, **Then** its bookings, its limits, what it sends and its exit code are the same as before this change.

### Edge Cases

- A log line that isn't readable is counted and named, and the other lines are still read. A folder with no replies says so and ends normally.
- A run that is still going: the figures are those so far; the command takes no lock and changes nothing.
- A mock run is named as one; its replies are never presented as a model's.
- A role name in a record that holds control characters or is very long is shown shortened and plain.
- Token counts that weren't reported are shown as "not reported", never as 0.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command `midigenesis replies RUN_DIR [RUN_DIR ...] [--json]` MUST read the records of each folder and give for each reply its
  role or song, status, what was cut off, cause, recoverable notes (yes, no or unknown), the number of recovered notes and the reported tokens, using MG-2871's one diagnosis.
- **FR-002**: It MUST read both kinds of run folder: a song factory run and a research run with a request log.
- **FR-003**: It MUST give the counts over all folders: replies by status (unknown included), songs without a usable plan, songs not
  sent yet, distinct requests, requests never sent, requests without a known end and unreadable lines.
  A request whose arrival is uncertain MUST count as one without a known end and MUST NOT be shown as an error reply (ruling 589).
  Each request without a known end MUST be named: the run, the song and its try or the role and the request, and the code that ended it, or that no end is recorded.
- **FR-004**: A fact that the record doesn't hold MUST be `unknown`; it MUST NOT become 0, `delivered` or `no_answer`.
- **FR-005**: Every run of the real validation tool that asks a model and writes a result file (`aisong`, `fullsong`, `bench`, `resume`) MUST
  add to the log line of each answer the length of its visible text, the number of whole notes and the diagnosis, and to the result file the
  diagnosis of the whole log. The result file MUST agree with the command. The log line says what was known when the answer came:
  that the music was refused is known only at the end, so only the result file and the command say it.
- **FR-006**: New facts MUST be added, never replace or rename one; records without them MUST still open in every reader that opens them today.
- **FR-007**: The feature MUST NOT send anything, ask a provider, read a key, change or add a booking, or change when a run stops. The
  spend file's lines MUST be the same as before.
- **FR-008**: The diagnosis MUST hold codes, counts and the names of the run, song, role and request only (FR-001 and FR-003 ask for these names): no
  reply text, prompt, key or account detail.
- **FR-009**: The command MUST write no file. A folder that is no run folder MUST be refused with its reason and an error exit; a wrong
  option MUST be refused with the usage. An option given twice is refused before the command reads anything, with the sentence that every command has (MG-1646).
- **FR-010**: Tests MUST include the planted fault of AC-2: a reply cut off at the output limit reported as delivered is caught, by the
  command and in the result file.

### Key Entities

- **Reply record**: what a run stores about one answer: role, end reason, failure, tokens, and now text length and whole notes.
- **Reply diagnosis**: MG-2871's status, interrupted material, cause and recoverable notes of one reply; `unknown` where the record is silent.
- **Run diagnosis**: the diagnoses of a folder with its counts and its state of the plan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With one command a person learns the status and cause of every reply of a run; nothing else has to be opened.
- **SC-002**: In the planted folders 100% of the replies get the expected status, cause and note count, and none that was cut off is called delivered.
- **SC-003**: 100% of the planted older records open, and no figure that they lack is shown as a number.
- **SC-004**: The files of a run folder have the same content before and after the command.
- **SC-005**: The spend file and the exit code of a run against the stand-in are the same as before this change.

## Assumptions

- MG-2871's rules stay as they are; this feature only gives them facts and shows the result.
- The real validation tool isn't run by hand for this feature; its part is checked by the automated tests against stand-ins only.
- `resume` can't be run with a stand-in (it refuses `--mock`), so its result file is checked by reading the code only; the other three
  commands are compared with the command's own reading in the tests.
- The new words of the command wait for the owner's yes (closeout/night-new-texts.md).
- A chart that was cut off isn't searched for notes here: its count is "unknown", and the text stays in the run folder for the person to read.
