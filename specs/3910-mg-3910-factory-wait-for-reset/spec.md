# Feature Specification: Factory --wait-for-reset (MG-3910)

**Feature Branch**: `feat/factory-reset-and-config-dir` (spec directory `3910-mg-3910-factory-wait-for-reset`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3910 (owner decision 344, relayed by the lead 2026-12-22, for Music's next build): "Factory
--wait-for-reset: a run waits for the CLI account's usage limit to reset instead of ending". A factory run on Claude
Code ends today when the account's weekly usage is at 100% or the five-hour pause limit is reached; a person must notice
the reset and start the run again. With an opt-in flag the run stays paused, looks at the usage now and then, and goes on
by itself with the songs it has not sent yet.

**Change** (lead brief 2026-12-22): when the owner resets the limit by hand, the reset time in Claude Code's replies does not
change, so only a working usage report can tell the run. Reports without figures are common. The run therefore stays paused
while the figures are missing and asks again at the next interval, instead of ending.

## What already exists (MG-3656, MG-3669, MG-3675, MG-3769, MG-3907, MG-3908)

- Before every Claude Code send the run checks, in order: the STOP and PAUSE files, the caps, the consent and a fresh
  usage reading. Weekly usage at 100% ends the run as stopped (`cli.usage.weekly_stop`, exit 5); five-hour usage at the
  arm's pause limit ends it as paused (`cli.usage.five_hour_pause`, exit 4).
- With `--auto-usage` the reading comes from Claude Code's own usage report, started with exactly `-p /usage`. Every read
  is one line in `usage-log.jsonl`. A reader failure is read again after 3, 30 and 60 seconds; an answer that looks like a
  model reply (`cli.usage.reader_model_reply_suspected`) or a set API-key variable (`cli.usage.api_key_set`) is never
  read again. With no reading the run pauses with `factory.usage_unknown`.
- A cell with an attempt is never sent again by `factory run`; only `factory rerun` makes a new attempt.
- One runner holds a run folder, with a heartbeat; `factory watch` and `factory status` read the folder.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, conservative and reversible default (lead decision).

- Q: Does a poll that fails use the reader's own retries (3, 30 and 60 seconds)? → A: Yes, they belong to one use of the reader and each is its own usage-log line; after them the wait asks again only one poll interval later. A suspected model reply or a set API key is never retried and ends the polling.
- Q: How far must usage drop before the run goes on? → A: Below both limits (weekly under 100%, five-hour under the arm's pause limit or not reported); no extra margin, because the next send is checked with its own fresh reading.
- Q: Which folder shows and controls the wait of an interleaved batch? → A: The run folder of the position that is due; its status shows the wait and its STOP and PAUSE files end it. The usage log stays in the interleave's output folder.
- Q: Does a song that Claude Code refused at the limit get sent after the reset? → A: No. It keeps its refused attempt; a person sends it again with `factory rerun`.
- Q: Which exit code does a run have that waited and then went on? → A: The one of its final state (0 done, 3 incomplete, 4 paused, 5 stopped); the wait itself has none.

- Q: Does a run also wait when the figures are missing before any limit was seen? → A: Yes. A run that was refused at the limit
  often gets no report right after it. Nothing is sent while the figures are missing, so waiting is as safe as ending.
- Q: Does the wait use a reading that several runs share (MG-3929)? → A: Yes, once that feature exists. The wait asks the run's
  one usage source, so nothing changes here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The run goes on by itself after the reset (Priority: P1)

A person starts a long batch in the evening with `--wait-for-reset`. During the night the account reaches its limit. The
run pauses, waits, sees that the limit has reset and sends the remaining songs. In the morning the batch is done.

**Why this priority**: this is the feature; without it hours of the account's window pass unused.

**Independent Test**: a planted Claude Code stand-in reports weekly 100%, then a low figure; the run sends every unsent
cell once and ends done.

**Acceptance Scenarios**:

1. **Given** a run with the flag and weekly usage at 100%, **When** the next send is due, **Then** nothing is sent, the
   run's state is paused with code `cli.usage.weekly_full`, and the runner stays alive.
2. **Given** a waiting run, **When** a poll shows weekly usage under 100% and five-hour usage under the pause limit,
   **Then** the run records the boundary and sends exactly the cells that have no attempt yet.
3. **Given** a run with the flag and five-hour usage at the pause limit, **When** the next send is due, **Then** the run
   waits in the same way with code `cli.usage.five_hour_pause`.
4. **Given** a waiting run, **When** a poll shows one limit has reset but the other is reached, **Then** the run keeps
   waiting and shows the code of the limit that is still reached.

---

### User Story 2 - Waiting never costs or risks anything (Priority: P1)

While it waits, the run only asks Claude Code for its local usage report, seldom, and writes down each time it did. It
never sends a song, never resends one, and stops asking when an answer looks wrong.

**Why this priority**: a wait can last days; a mistake in it would repeat.

**Independent Test**: count the stand-in's starts and compare attempts and the event log before and after a wait; plant a
model-like answer during the wait.

**Acceptance Scenarios**:

1. **Given** a waiting run, **When** it polls, **Then** the program is started with exactly `-p /usage`, polls are at
   least the poll interval apart, each poll is one event of the run and at least one usage-log line, and the numbers of
   cells, attempts and sends do not change.
2. **Given** a waiting run, **When** a poll's answer looks like a model reply, **Then** the program was started once for
   that poll, no further poll is made, and the run ends paused with `factory.usage_unknown` and a message that names the
   reader's code and says the polling stopped.
3. **Given** a waiting run, **When** a poll gives no figures for another reason, **Then** the run stays paused with
   `factory.usage_unknown`, asks again one interval later, and goes on when the figures are back and under the limits.
4. **Given** a run with the flag, **When** a reading before or after a send gives no figures, **Then** it waits in the same
   way and sends nothing.
5. **Given** a run whose earlier cell is uncertain, refused, held or failed, **When** the run resumes after a wait,
   **Then** that cell is not sent again.

---

### User Story 3 - Consent and plan still count after the wait (Priority: P1)

The person approved one exact plan for a limited time. After a long wait the run checks both again before it sends.

**Why this priority**: consent is the product's promise; a wait must not stretch it.

**Independent Test**: let the consent pass its age limit during a planted wait; nothing is sent.

**Acceptance Scenarios**:

1. **Given** a waiting run whose consent passed its age limit, **When** usage has dropped, **Then** the run ends paused
   with `consent.stale` and nothing is sent.
2. **Given** a waiting run whose recorded plan was changed or removed, **When** usage has dropped, **Then** the run ends
   paused with `factory.plan_changed` and nothing is sent.
3. **Given** a person who approved the same plan again during the wait, **When** usage has dropped, **Then** the run goes
   on and later attempts name the new consent.

---

### User Story 4 - The person can see and end the wait (Priority: P2)

**Why this priority**: a silent process that waits for days must be visible and easy to end.

**Independent Test**: read `factory status` and `factory watch` during a planted wait, then set STOP, PAUSE or a short
maximum wait.

**Acceptance Scenarios**:

1. **Given** a waiting run, **When** the person runs `factory status`, **Then** it shows paused, the code, when the wait
   began, when the next poll is due and when the wait ends at the latest.
2. **Given** a waiting run, **When** the person runs `factory watch`, **Then** the watch goes on and reports no stall.
3. **Given** a waiting run, **When** the person sets STOP or PAUSE, **Then** the wait ends within 5 seconds with
   `factory.stop_file` (stopped) or `factory.pause_file` (paused), and nothing is sent.
4. **Given** a waiting run, **When** the maximum wait has passed, **Then** the run ends paused with
   `factory.reset_wait_expired` and nothing is sent.

### Edge Cases

- A send that was going when the limit was reached finishes and is recorded before the wait begins.
- A send that Claude Code refuses because the usage limit was reached (`cli.usage_limit`): the cell stays refused and is
  never sent again by the run. The wait begins when the reading taken after that send confirms a reached limit or gives no
  figures; when it shows usage under both limits the run stops with `factory.spend_refusal` as today. Every other spend, credit or login refusal stops the run.
- A send whose budget receipt could not be settled (no reading after it): the record says so as today and the run waits. When
  the reader refused for good (a suspected model reply, an API key), it ends with `factory.usage_unsettled` as today.
- A reading right after a resume shows the limit again: a new wait begins, with its own maximum.
- Another runner takes the folder over: the waiting run ends with `factory.runner_superseded` and changes nothing.
- The process or the computer stops during the wait: the folder reads paused with no live runner; the same command starts
  again and sends only cells without an attempt.
- The quiet file (`QUIET` or `gate.lock` in the quiet folder) is present when a poll is due: the poll waits until it is
  gone, so nothing is started in a quiet window.
- In an interleaved batch the wait belongs to the run folder of the position that is due; its STOP and PAUSE files end it
  and the interleave ends there with the same code.
- The limit is reached, or the figures are missing, after the last song: the run does not wait, because nothing is left to
  send. It ends as it does without the flag.
- An earlier reply named a session limit that has not reset yet: the wait makes no usage reading before that time.
- A poll says that the login uses extra usage: the run ends stopped and sends nothing more, whatever the figures say.
- The flag on a mock arm never waits (a mock arm has no usage).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `factory run` and `factory interleave` MUST accept `--wait-for-reset`. It is off by default. Without it
  every state, code, exit code, output line and stored byte MUST be as before.
- **FR-002**: The flag MUST be refused with `cli.usage`, before anything is written or sent, when `--auto-usage` is
  missing (there is no other way to see the reset) or on any other factory command, `factory rerun` included. So MUST each
  of its two options without the flag, outside its range, or with an interval longer than the longest wait.
- **FR-003**: With the flag, a reading at or above a limit MUST begin a wait after every send that is going has ended and
  been recorded. A reached limit MUST then show as `paused`, never as `stopped` (only STOP, a takeover and extra usage stop a waiting
  run, FR-010, FR-016), with code `cli.usage.weekly_full` when weekly
  usage is at 100%, else `cli.usage.five_hour_pause`; the code follows the newest reading. A reading without figures MUST
  begin or continue a wait with code `factory.usage_unknown`, unless FR-006 ends it.
- **FR-004**: While waiting, the run MUST ask for usage only through the MG-3908 reader (exactly `-p /usage`), the first
  time one poll interval after the wait began and then at least one interval after the previous poll ended. The interval is
  10 minutes by default; `--reset-poll-minutes` accepts 5 to 120. A poll is one use of the reader, with that reader's own
  retries of a failed report (MG-3773).
- **FR-005**: Every poll MUST be logged: the reader's usage-log line or lines, and one `reset_poll` event in the run's
  event log with the figures or the failure. A poll MUST NOT create or change a cell, an attempt or a send count.
- **FR-006**: A refusal of the reader (a suspected model reply, or an API-key variable that refuses the read) MUST end the
  polling at once: the run ends `paused` (exit 4) with `factory.usage_unknown` and a message holding the reader's own note and
  "the wait for the reset ended; no further usage reading is made".
- **FR-015**: Any other poll without figures (a failed, late or unreadable report, or one without figures) MUST keep the run
  paused and MUST be followed by the next poll one interval later, until the maximum wait. When the reader names the time of its next read (the
  folder limit of MG-4108, `cli.usage.folder_limit`), the next poll MUST be at that time instead, whether it is sooner or later than one interval;
  no program was started for the poll before it. `cli.usage.start_record_unwritable` names no time, so it is asked again one interval later. The status MUST show the reason, how
  many polls in a row gave no figures, and no figures; unknown figures MUST never be shown or used as 0%.
  A rejection or extra usage that Claude Code names without a weekly figure is such a case: the figure is null with `weekly_reported` false
  in the status, the attempt's record, the usage log, `usage.json` and the login's shared reading, `weekly=unknown` in the event log and
  "unknown" on the studio's run page. The rejection still holds the run. A reading with no weekly figure and nothing that holds the run
  is no valid reading.
- **FR-016**: The wait MUST follow what Claude Code itself reports (MG-3929, MG-4047). A window with status "rejected" counts as reached
  whatever its figure says. A cell refused by the session limit or the weekly limit begins a wait like the older wording, when the
  reading after it shows a reached limit or no figures. A session limit's own reset time MUST be waited for before the next reading, also
  when a new command finds it in the records; until that time the wait shows `factory.session_limit`. Extra usage found by a poll MUST end the run as `stopped` with `cli.usage.extra_usage`.
- **FR-007**: When a poll shows weekly usage under 100% and five-hour usage under the pause limit (or not reported), the
  run MUST check again that the recorded plan is the approved one and that the consent covers a send (plan, CLI version,
  age, program). A changed plan ends the run paused with `factory.plan_changed`, a stale consent with `consent.stale`;
  both exit 4 with nothing sent.
- **FR-008**: On resuming, the run MUST record one `reset_resume` event with the wait's start and the figures before and
  after, and then send only cells that had no attempt when the run began and still have none. It MUST NOT send again any
  cell that is uncertain, refused, held or failed. All per-send checks (files, caps, consent, a fresh reading) still run
  before each send, and the cell and spend caps count over the whole command, before and after a wait.
- **FR-009**: A wait MUST end after a maximum time with `factory.reset_wait_expired` (paused, exit 4). The maximum is 168
  hours by default; `--reset-max-wait-hours` accepts 1 to 192. It counts per wait.
- **FR-010**: STOP, PAUSE and a takeover by another runner MUST end a wait within 5 seconds with their existing codes; set while a
  usage report is being read, they end it when that read ends.
- **FR-011**: The run folder's status MUST show a wait: state, code, message, and a `waiting` part with the start, the
  next poll, the latest end, the number of polls and the last figures. `factory status` prints these; `factory watch`
  goes on while the waiting runner lives and reports no stall. When the runner is gone the watch ends as paused.
- **FR-012**: When the consent will pass its age limit before the latest end of the wait, the wait's first message MUST
  say until when the consent holds, so the person can approve the same plan again during the wait; attempts after the
  resume MUST name the consent then on disk.
- **FR-013**: The help text and `docs/cli/README.md` MUST describe the flag, both options, the codes and what is and is
  not sent.
- **FR-014**: Tests MUST use the planted stand-in only; no real Claude Code, model or network.

### Key Entities

- **Wait**: reason code, start, next poll, latest end, polls made, last figures; lives in the run's status while it lasts.
- **Boundary**: the `reset_resume` event between the last send before and the first send after a wait.
- **Poll**: one use of the usage reader by a waiting run; an event and usage-log lines, never a cell, attempt or send.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted reset, 100% of the unsent songs are sent exactly once with no action by a person.
- **SC-002**: During a planted wait, 0 cells, attempts or sends are added, and 0 polls are closer together than the
  interval, except a poll at the time that the reader named (FR-015).
- **SC-003**: In every planted fault (model-like answer, API key set, stale consent, changed plan, expired
  wait, STOP, PAUSE), 0 songs are sent after the fault and the run names its reason.
- **SC-005**: After any number of planted reports without figures, 0 songs are sent, and the run goes on by itself once a report
  shows usage under the limits.
- **SC-004**: A run without the flag passes every earlier factory test unchanged.

## Assumptions

Lead decisions under the owner's standing rule (reversible):

- A resume that finds a stale consent ends the run paused rather than keeping the process alive; the person approves the
  plan again and starts the same command, or approves it again before the reset (FR-012).
- `factory rerun` is one deliberate new attempt of one cell, so it does not wait.
- Only a refusal of the reader ends the polling. A failed report is a local read without a model call, so asking again every 10
  minutes costs nothing, while an ended run would miss a reset by hand. This replaces the first version, in which any failure
  ended the polling.
- The maximum wait is a little over one weekly window at most (192 hours), because a longer wait means something is wrong.
- The studio's factory page does not offer the flag in this feature.
