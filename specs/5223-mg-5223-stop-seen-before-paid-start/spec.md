# Feature Specification: A factory job looks at the stop again after the usage reading, before a paid song starts

**Feature Branch**: `feat/mg-5223-stop-seen-before-paid-start` (MG-5223)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5223 (MONEY; gap of MG-4562 FR-002, which has passed): "a factory job looks at the stop again after the usage reading, before a paid song starts."
Lead, 2026-12-26: every stop that forbids a new paid start gets the second look at the last point before the send is booked.

**The gap in this version** (read at b520fe3526; the first point also shown with the stand-in program, 11 of 11 runs; code places in plan.md):

- Before each paid song a job looks whether the run is stopped, and then reads the usage. The reading can take seconds, or minutes when it fails and is tried again. The job does not
  look again after it.
- While it reads, the reply of another job cannot stop the run: that job has to wait until the reading is over. So a song whose reply could not be stored, or was
  refused for the weekly limit, the credit or the login, is followed by one more paid song.
- After most refusals the usage is read once more before the run is stopped. During that reading too another job can start a song.
- A person who sets the STOP or PAUSE file while a job reads the usage is not heard either: the song starts.

## Clarifications

### Session 2026-12-26

Autonomous run: each answer is the writer's careful default, not an answer of the owner. "Lead" marks a decision of the engineering lead.

- Q: Which stops get the second look? → A: Every one that forbids a new paid start (lead): what another job's reply brings, the person's STOP and PAUSE files, the
  Offline choice, a consent that no longer covers the song, the planned caps, a run folder taken over, and the wait for a quiet machine. The list is in "Stops" below.
- Q: May a song end that was already booked when the stop came? → A: Yes (lead). It is never cut; its reply is stored as today.
- Q: Another job's reply has come, but its song is not closed yet (its usage is still being read, its record is not written). May a new song start? → A: No. The
  start waits until that song is closed, because only then is it known whether the run goes on. Today it starts.
- Q: When has a reply "come"? → A: When Claude Code (or the provider's answer) has ended and the send is back in the runner. A reply that is still being written holds
  no other song back.
- Q: Does that wait slow a batch down? → A: Only when a start meets a song that is being closed. Normally that is short: a shared reading or the reply's own usage event
  starts no program.
- Q: Is the usage read again after such a wait? → A: Yes, the job starts from its first look. A shared reading that is still valid is used, as today.
- Q: Does this also hold on a route without a usage reading (the API, the stand-in route)? → A: Yes. There is one look right before the song is booked, and a start
  waits for a song that is being closed. Without a reading the two looks fall together.
- Q: How long can a start wait at most? → A: One usage reading may take 300 s and is tried four times, with 3, 30 and 60 s between: about 21.5 minutes when Claude Code
  hangs every time, and longer when another run's reading has to end first. With N jobs up to N - 1 songs can be closed one after another during the wait. There is no
  new time limit: the reading's own limit ends it, and then the run pauses as today. With `--auto-usage` a start already waits for a reading that is running, because
  readings are taken one at a time; new is the wait for the rest of the closing.
- Q: Does the person learn of a long wait? → A: Yes. When a start has waited 60 s, the command prints one line, once for each wait: "cell N: the reply has come; the next
  song waits until the usage after it has been read." On a route that reads no usage its end is "until its record is finished." The studio's page shows no new line, as with the other lines of the command.
- Q: Does the person see anything else new? → A: No. The other texts, the codes, exit codes, event kinds and records stay as they are; there is only one song less.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No paid song after a reply that ends the run (Priority: P1)

**Why this priority**: today one more song per other job can be sent and paid for after the reason to stop is there.

**Independent Test**: planted subscription route, two jobs, no real program. The usage reading before song 2 is held until song 1's reply has come; that reply is
one of the kinds in "Stops". Song 2 never starts.

**Acceptance Scenarios**:

1. **Given** two jobs, **When** song 1's reply cannot be stored while the job of song 2 reads the usage, **Then** song 2 is not started, and the run ends with
   `factory.reply_unsaved` and exit code 5.
2. **Given** the same with a reply refused for the weekly limit, the credit or the login, **Then** song 2 is not started, and the run ends with the code, text and
   exit code that this refusal has today.
3. **Given** the same with each other kind in "Stops", **Then** the same holds with that kind's own code.
4. **Given** songs 1 and 2 are both under way and song 1 is refused for the weekly limit, **When** song 2 ends while the usage after song 1 is still being read,
   **Then** song 3 is not started, and song 2 is stored as replied.

### User Story 2 - A person's STOP or PAUSE counts until the song is booked (Priority: P1)

**Why this priority**: the person asked for no more paid songs, and the file was there before the song was booked.

**Independent Test**: one job; the STOP file is written while the usage before song 1 is being read; no song is sent.

**Acceptance Scenarios**:

1. **Given** one job that reads the usage before song 1, **When** the STOP file appears, **Then** no song starts and the run ends as it does today with a STOP file.
2. **Given** the same with the PAUSE file, **Then** no song starts and the run pauses as today.
3. **Given** the STOP file appears after song 1's program has started, **Then** song 1 ends and is stored, and song 2 does not start (as today). Between the booking and
   the start of the program MG-4562 FR-009 holds: the song is refused with `factory.run_stopping` and nothing is sent.

### User Story 3 - A batch without a stop runs as before (Priority: P2)

**Independent Test**: two jobs, four songs, no stop; the reply of song 1 comes while the job of song 2 reads the usage: all four songs are sent once.

**Acceptance Scenarios**:

1. **Given** a reply that ends nothing, **When** another job has to wait for its song to close, **Then** that job goes on afterwards and every song is sent once.
2. **Given** a run that waits for the reset of a limit, **Then** it goes on after the reset with the songs that were not sent.
3. **Given** a start that has waited 60 s for another song to close, **Then** the command prints the line of the Clarifications once.
4. **Given** a stored usage hold that was there at the first reading and is gone at the next one, **Then** the song is sent, not refused.

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --jobs 1 (stand-in for Claude Code)
INPUT     2 songs; the stand-in answers the first usage reading only when a file appears; the test writes DIR/STOP first, then that file
SEES      the run's last lines and exit code as with a STOP file that was there before the start; nothing was sent
STORED    no cells/001/attempt-1; events.log has no start line
KILL      ended while the reading waits, run again with the STOP file still there: no song starts; without it: each song is sent once
NOT       the same run without the STOP file: both songs are sent
TEST      cli.factory_stop_during_usage (new), gate tier, runs the midigenesis_ws program
```
```
PATH      (core) the factory runner over the planted subscription route; two jobs; no window or command beyond the one above
INPUT     4 songs; the usage reading before song 2 is held until song 1's reply has come; one run per kind in "Stops"
SEES      the run's code and exit code of that kind; 1 send
STORED    song 1's record as today for that kind; no cells/002/attempt-1
KILL      nothing new is stored: a run that is ended and started again behaves as today
NOT       song 1's reply is fine: 4 sends
TEST      core.factory_run (extended), gate tier; it calls the runner
```

### Stops

The stops that forbid a new paid start, with the code that each has today. "Another job's reply" also covers what is set while that song is closed.

| Found where | Kind | Code today |
|---|---|---|
| another job's reply | a file of the reply could not be stored | `factory.reply_unsaved` |
| another job's reply | weekly limit, credit, login | `factory.weekly_limit`, `factory.credit_limit`, `factory.login` |
| another job's reply | Claude Code's own check, a model limit, an unknown limit | `factory.claude_check`, `factory.model_limit`, `factory.spend_refusal` |
| another job's reply | session limit, network, overload, rate limit | `factory.session_limit`, `factory.network`, `factory.overload`, `factory.rate_limited` |
| another job's reply | the command line differs from the plan | `factory.argv_mismatch` |
| another job's reply | the stored usage hold | the hold's own code |
| another job's reply | the reply says Offline or "Local only" was chosen | `net.offline`, `net.local_only` |
| another job's reply, with `--wait-for-reset` | a limit is reached or the figures are missing: the run waits | `cli.usage.weekly_full`, `cli.usage.five_hour_pause`, `factory.usage_unknown` |
| closing another job's song | its record could not be rewritten; its usage could not be settled; the same unknown error twice; another model answered | the code of the write that failed (`io.rename` when the file cannot be replaced), `factory.usage_unsettled`, `factory.repeated_error`, the model-changed code |
| the person | STOP file, PAUSE file | `factory.stop_file`, `factory.pause_file` |
| the person | Offline or "Local only" chosen | `net.offline`, `net.local_only` |
| the person | the consent withdrawn, changed or too old; another login approved | `consent.stale`, `factory.config_dir_changed` |
| the plan | the money cap (it can change while a song is closed, when its real cost is stored); the song cap | `factory.cap_usd`, `factory.cap` |
| from before | the session limit named by an earlier reply; a model change that is not approved yet | `factory.session_limit`, the model-changed code |
| another runner | the run folder was taken over | `factory.runner_superseded` |
| the machine | QUIET file or a running gate | no stop: the start waits, as today |

### Edge Cases

- Both jobs' replies come at the same moment: each song is closed; neither job waits for itself, and the run ends or goes on as today.
- Three or more jobs: every job that wants to start waits until no song is being closed. No number of jobs gives an extra start.
- The reply comes at the very moment in which the other song is booked: the song that is booked first may end (FR-004).
- The usage reading after a song hangs: other starts wait until it ends or fails (Clarifications: how long). When it fails, the run pauses with
  `factory.usage_unsettled` as today.
- More songs end while a start waits: it waits for each of them, at most one for each other job.
- A usage hold is found at the first reading, the start then has to wait, and the hold is gone at the next reading: the hold that was found is forgotten, and the song
  is sent. If the hold is still there, the song is refused as today.
- A file or choice that comes after the last look and before the song is booked can't be seen any more; that song counts as booked (FR-004).
- A STOP file that is set while a start waits: no song starts, and the run ends with the STOP file's code, unless a reply has already stopped the run.
- A reply that ends the run comes while the reading of the other job itself forbids the start (limit reached, no figures): the rules of today decide which code stays.
- The last song: with nothing left to start there is nothing to wait for.
- Arms that take turns (interleaved plan): each arm runs one job at a time, so only the person's and the machine's stops are new there.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After the usage reading and right before a song is booked, the job MUST look again at every stop in "Stops". If one is there, the song MUST NOT start.
- **FR-002**: A song MUST NOT start while the reply of another song has come and that song is not closed yet. Closed means: its record is written and every stop
  that follows from it is set.
- **FR-003**: After such a wait the job MUST begin again with its first look, and the usage MUST be read again by the rules of today.
- **FR-004**: A song that was already booked when the stop came MUST NOT be cut. Its reply is stored as today.
- **FR-005**: Except the line of FR-010, codes, texts, exit codes, event kinds, record fields and the rule which stop outranks which MUST stay as they are.
- **FR-006**: The wait MUST end by itself on every path: the other song is closed, fails or is refused, or its record cannot be written. No job waits for itself.
- **FR-007**: A batch without a stop MUST send every song exactly once, with any number of jobs, also with the wait for a reset.
- **FR-008**: Nothing is sent twice: a song that was kept from starting MUST have no attempt, so the next run can send it.
- **FR-009**: FR-001, FR-002 and FR-004 MUST hold on every route, also on one that reads no usage.
- **FR-010**: When a start has waited 60 s for another song to close, the command MUST print the line of the Clarifications for its route, once for each wait.
- **FR-011**: What the first reading found for a song (a usage hold, figures) MUST NOT be used after a wait; only the last reading counts.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001 (person, machine) | `core.factory_run` (extended): STOP, PAUSE, Offline, consent removed, taken over, QUIET set during the reading; money cap passed by song 1's stored cost; `cli.factory_stop_during_usage` (new) | A: the second look is missing |
| FR-001 | the same | B: the second look comes before the reading |
| FR-001, FR-002 (each kind of reply) | `core.factory_run` (extended): one run for each code in the rows "another job's reply" and "closing another job's song"; the reading before song 2 is held until song 1's reply has come | A, B; C: one kind (credit) is left out |
| FR-002 (closing) | `core.factory_run` (extended): song 2 ends while the usage after song 1 is read; song 1 refused for the weekly limit | D: a start does not wait for a song that is being closed |
| FR-003, FR-006, FR-007 | `core.factory_run` (extended): the same barrier with a good reply, two and three jobs: 4 sends, one each | E: the waiting job is not told that the song is closed |
| FR-004 | `core.factory_run` (extended): song 2 already booked when song 1 is refused: song 2 is stored as replied | the existing MG-4562 case |
| FR-010 | `core.factory_run` (extended), with a shorter limit set by the test: one line for one wait; no line without a wait | G: the line is left out |
| FR-011 | `core.factory_run` (extended): a hold at the first reading, song 1 being closed, no hold at the second: song 2 is sent | F: the hold that was found is kept |
| FR-005 | existing `core.factory_run`, `cli.factory_auto_usage` and `cli.factory_unsaved_two_jobs` cases stay unchanged, except the two counts explained under SC-005 | a changed code or text |
| FR-009 | `core.factory_run` (extended): the mock route with two jobs; song 1's record cannot be rewritten; no song starts while it is being closed | D |
| FR-008 | every new case: no attempt folder for the song that was kept back | as A |

Every new test waits for a signal of the other side, never for a time. A time limit only ends a broken run, and then the test is red.

### Key Entities

- **Look**: the check of every stop, before the usage reading and again right before the song is booked.
- **Booked**: the song's attempt record and its start line are written; from here on it counts as sent.
- **Reply has come**: the send is back in the runner, that is, Claude Code (or the provider's answer) has ended.
- **Song being closed**: the reply has come, but its record or a stop that follows from it is still missing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each kind in "Stops", 0 songs start when the stop was there at the last look; without the repair each kind that can come up
  during the reading or the closing sends at least 1 song too many (the earlier session limit, an unapproved model change and the song cap are found by the first look today).
- **SC-002**: With a STOP file set during the first usage reading, 0 songs are sent by the real command.
- **SC-003**: A batch of 4 songs without a stop sends 4 songs, each once, with 1, 2 and 3 jobs.
- **SC-004**: Each planted fault A to G turns at least one named test red; the unchanged program is green before and after.
- **SC-005**: 0 changed texts, codes and event kinds: the existing factory tests pass without an edit of their expected texts (the line of FR-010 is new). Two counts
  in them follow the new rule; "Counts of older tests" below says why the new numbers are right.

### Counts of older tests

- **`cli.factory_auto_usage`, AC-1 (three songs, two jobs): 6 to 9 usage readings, before: exactly 6.** Each song still has one reading before and one after it: 6. Only
  one job at a time reads the usage before a song. When a reply comes during that reading, the job must not use what it read (FR-011) and reads again after the wait
  (FR-003). One reply can spoil at most the one reading that is under way, and there are three replies, so at most 3 more. A reading sends no song and costs nothing.
  The test still asks that every line is a good reading and that every song has its own reading before and after it.
- **`cli.factory_auto_usage`, AC-6 (weekly figures only): exactly 6, now with one job, before: the default of 8 jobs.** With one job no reply can come during a reading, so
  the exact number stays a check. The case is about the figures, not about jobs.
- **`cli.factory_unsaved_two_jobs`: song 2 may be missing, before: always sent.** The stand-in answers song 1 at once, often while the other job still reads the usage for
  song 2. Then song 2 must not start: that is FR-001. The test now asks: if song 2 was started, it is stored (or refused with `factory.run_stopping`, nothing sent); if
  not, it has no attempt. That a second song which is under way is stored is held by a barrier in `core.factory_run` ("ends-during-reading"), without chance.

## Assumptions

- MG-4562's FR-002 becomes true with this feature. Its early stop and its event stay. Its look before the program starts (FR-008, FR-009) stays too; its second
  look after the usage reading is the same look as this feature's and exists once.
- The stand-in programs of the tests are used throughout: no model, no network, no spend.
- Same place, other ids: MG-4573 (headroom), MG-4574 (command line hash), MG-4462 (the hold right before the start), MG-3910 (wait for the reset).
- Page: docs/cli/README.md ("A reply that cannot be stored": "The run stops before the next send") already promises this. The paragraph
  "Before each send it checks, in order ..." gets two sentences: "For the CLI route these checks are made again after the usage reading. On every route no song starts while another
  one's reply has come but its record isn't finished."
- Two runs in two folders with the same login don't see each other's stops; this stays as it is.
- `cli.factory_unsaved_two_jobs` (tests-only repair e907c7ba4a) names MG-5223 as not seen there. When this feature joins, that comment is brought up to date.
