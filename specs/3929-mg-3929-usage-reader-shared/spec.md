# Feature Specification: MG-3929 Usage reader: longer limit, one shared recent reading per login, weekly figure from the replies, figures-missing reports retried

**Feature Branch**: `feat/usage-reader-shared` (from integ/music-drop-3907 at 512f3d6169)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Lead brief 2026-12-22 from the f200 rehearsal usage logs: Claude Code's usage report scans all local session
history and often needs more than 90 s; reads on one machine take turns, so several runs starting together block each
other; one real report had Claude Code's own heading lines but no figures and was treated as a possible model reply,
which is never retried. Extends MG-3908, MG-3773 and MG-3911.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default.

- Q: How long does a run wait for another run's read? → A: 330 s (the 300 s limit plus 30 s). Superseded by the
  lead-review session below: 390 s (limit, 60 s hold and 30 s).
- Q: What if the wait runs out (the other read is still going)? → A: The run checks the shared reading once more and,
  if there is none it may use, reads the report itself, as before. Superseded by the lead-review session below: a run
  whose wait ran out starts no read and fails as a reader failure.
- Q: How is a "figures missing" report retried? → A: With the existing retry waits of the factory reader (3 s, 30 s,
  60 s); each try is one usage-log line.
- Q: Does a run that used a shared reading write it again? → A: No; only a real, successful read writes it.
- Q: Is a reading with no five-hour figure shared? → A: Yes, as five-hour not reported (never as 0%).

### Session 2026-12-22 (lead widening, MG-3929 row, AC-1..AC-7)

- Q: How long is a shared reading valid? → A: 300 s from its source time, also after a send of this or another run
  (replaces the 120 s of the first draft).
- Q: Where else does a figure come from? → A: A finished reply's own rate-limit event (weekly window utilisation,
  0.01 = 1%, its status and its own time stamp); it settles the receipt and is written to the shared reading, with no
  usage read. Claude Code does not document this event (recorded source_documented false). Checked against 451 events
  in 443 recorded f200 streams: every one has the weekly window only (no five-hour window), status allowed, one reset
  time, figures from 0 to 0.69, and a time stamp.
- Q: Which figure counts when two disagree? → A: The newest by source time, also when lower (the owner resets usage by
  hand and the reset time stays the same); an older one never replaces a newer one; at the same time the higher counts.
- Q: What does a status other than allowed mean? → A: The weekly stop, as 100% is. (Superseded by the session
  "rate-limit statuses" below: allowed_warning still sends.)
- Q: What follows a report without figures? → A: The shared file records the attempt (time and reason, no figure); no
  run of that login starts another usage read for 60 s; a recorded failure is never a figure and never lets a send
  through.

### Session 2026-12-22 (lead review: many lanes on one lock)

- Q: Music runs up to 60 lanes of one login at once. Do waiting lanes each read in turn? → A: No. While a lane waits
  for the turn it looks at the shared file every 250 ms and takes a valid reading the moment one is written; only the
  lane holding the turn reads, and a lane whose wait ran out starts no read.
- Q: Does one hung or failed read pause every lane? → A: No. Every failed read that started (no answer within the
  limit, an exit code, no figures, a suspected model reply) is recorded in the shared file and holds the login for
  60 s. Each lane returns one recorded failure once, which costs it one of its four tries (the first and the three
  retries of the factory); on its next try it waits for the hold to end or a reading to appear, without using a try.
  So one hung read then an answer: every lane goes on and two reads start; four failures in a row: every lane pauses
  and nothing is sent.
- Q: Why a 300 s read limit and not 60 s? → A: User Story 1: a recorded Claude Code usage report took about two
  minutes, so the 90 s limit before this feature failed real reads. The 300 s limit stays.
- Q: Can a test folder move the real program off the machine-wide lock? → A: No. MG_TEST_USAGE_LOCK_DIR (lock only)
  and MG_TEST_USAGE_SHARE_DIR (lock and shared reading) apply to the planted stand-in only; the real program refuses
  to read while either is set (cli.usage.test_folder_set), so its run sends nothing.

### Session 2026-12-22 (lead: rate-limit statuses, research finding on a9fe87a1e0)

Source: the Agent SDK reference, SDKRateLimitEvent (code.claude.com/docs/en/agent-sdk/typescript#sdkratelimitevent:
status "allowed" | "allowed_warning" | "rejected", utilization, resetsAt) and RateLimitInfo
(code.claude.com/docs/en/agent-sdk/python#ratelimitinfo: "allowed_warning" means approaching the limit, "rejected" means
the limit was hit; rate_limit_type "five_hour" | "seven_day" | "seven_day_opus" | "seven_day_sonnet" | "overage";
utilization 0.0 to 1.0). The stream's own spelling (rateLimitType, isUsingOverage, overageStatus, unifiedWindows) is
from the recorded f200 streams (589 events), not from the reference; isUsingOverage and unifiedWindows are not in it.

- Q: What do "allowed" and "allowed_warning" mean for a run? → A: Both send; the run goes by the percentage only (the
  owner's rule: run until 100%).
- Q: What does "rejected" mean? → A: For the weekly window (the window's status, or the event's status with a
  rateLimitType seven_day): the weekly stop (cli.usage.weekly_stop). seven_day_opus and seven_day_sonnet limit one
  model family only: the reading goes by its percentage and MG-4047 stops that model's run from the refused reply. For the five-hour window (the event's rateLimitType
  "five_hour"): the five-hour pause until its reset (cli.usage.five_hour_pause), never the weekly stop. Rejected with
  no readable type: no reading from the event; a normal usage reading is taken before the next send.
- Q: And an unknown or missing status? → A: The event gives no reading and is never shared; the shared reading is
  dropped so that a normal usage reading is taken before the next send; the run does not end.
- Q: What does isUsingOverage true mean? → A: In any event of the reply (also one without a weekly window) it stops
  the run with cli.usage.extra_usage: further sends could cost money. It is written to the shared file, held for 24 h
  from its time, and no later percentage clears it (reversible lead decision on the hold).
- Q: A utilization above 1? → A: It counts as 100% (the weekly stop). Negative or not finite: malformed, no reading.
- Q: Does a shared file of the first schema still count? → A: No: the schema is mg.cli_usage_shared/2 and a /1 file is
  ignored (a fresh read follows), so a limit_reached written by the earlier drop never ends a run.

### Session 2026-12-22 (lead: counted failures and safe shared writes)

- Q: How many tries does a run spend on failures of other runs? → A: One for every failed read of the login since
  the run's start (or its last reading, or the login's last good read), counted by a running number in the shared file
  written under the lock. A run that did not look during a failure's hold is charged too; time does not decide it.
  (Found by agent-guard: a lane that missed a whole-second hold kept a try and started a fifth read, diagB repeat 4.)
- Q: What if the shared file cannot be replaced? → A: The write retries for at most 2 s under the same lock; readers
  open the file only briefly and (on Windows) with delete sharing. When it still fails, the failure is logged, the
  reading is not counted as shared, and the file is removed or marked untrusted (a marker honoured for 300 s, so a
  marker left by a crash never blocks the login), so no lane uses the older reading it holds. No failed write was seen
  in agent-guard's instrumented runs: this is a protection, not a named cause. The third start of
  manyLanesOneHangThenAnswer (once, under load) is not reproduced: cause not proven.
- Q: How many reads can start while every read fails and runs keep arriving? → A: A run that begins after a failure is
  not charged for it, so each new run brings its own four tries; but a read starts only when no failure of the login is
  within its 60 s hold, and only the run holding the machine's turn reads. So the whole share folder starts at most one
  read per hold plus read time: at most about 60 reads an hour when each read fails at once, about 10 an hour when each
  runs into the 300 s read limit. There is no other upper limit per hour while runs keep arriving. A cap for the whole
  folder (failures since the last good read, then no read until a reading is typed in or a longer hold ends) would be a
  small change (one check in the look and one test); it is left to research's ruling, and --auto-usage stays off until
  then.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A slow usage report is still read (Priority: P1)

A factory run asks Claude Code for its usage report before sending. The report takes two minutes. The run waits for it
(up to 5 minutes) and gets the figures instead of giving up after 90 s.

**Acceptance Scenarios**:

1. **Given** a report that answers after more than 90 s and less than 300 s, **When** a run reads usage, **Then** the
   figures are read.
2. **Given** a report that does not answer within 300 s, **When** a run reads usage, **Then** the read is stopped and
   fails as a reader failure; nothing is sent.

### User Story 2 - Runs that start together read once (Priority: P1)

Four runs on the same login start at the same moment. One of them reads the report; the other three wait their turn and
then use that fresh reading instead of reading again.

**Acceptance Scenarios**:

1. **Given** four runs starting together on one login, **When** each needs a reading, **Then** exactly one report is
   read, and the other three use it, each logging it as shared with the time it was read.
2. **Given** a shared reading older than 300 s from its source time, damaged, dated in the future, or written for another login, **When** a
   run needs a reading, **Then** it is ignored and the run reads the report itself.

### User Story 3 - A report without figures is retried, not treated as a model reply (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a report with Claude Code's own heading lines but no session or weekly figures, **When** it is read,
   **Then** it is a reader failure ("figures missing") and is retried as other reader failures are.
2. **Given** other text with no usage line and no heading line, **When** it is read, **Then** it stays a suspected model
   reply and is never retried.

### User Story 4 - An unknown reading never lets a send through (Priority: P1)

**Acceptance Scenarios**:

1. **Given** every read fails (time-out, figures missing, suspected model reply), **When** a run would send, **Then**
   nothing is sent and the usage is never shown or logged as 0%.

### User Story 5 - A reply's own figure keeps every run current without usage reads (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a reply whose stream holds a weekly rate-limit event, **When** the send ends, **Then** the receipt is
   settled with that figure (five-hour not reported) and the next send of any run of the login uses it, with no usage
   read.
2. **Given** a newer event with a lower figure (a manual reset), **When** it arrives, **Then** it counts; **Given** an
   older one, **Then** it never replaces the newer one.
3. **Given** a missing or malformed event, or one without a weekly window, **When** the send ends, **Then** nothing
   changes (the usage read settles the receipt as before).
4. **Given** a shared figure of 100% or an event status other than allowed, **When** a run would send, **Then** it
   stops before its next send.

### User Story 6 - Many lanes share one lock (Priority: P1)

Music runs up to 60 lanes of one login at once. One hung or failed read does not pause them all, and waiting lanes
take a fresh reading the moment it is written.

**Acceptance Scenarios**:

1. **Given** 60 lanes starting together, the first read hanging until its limit and the second answering, **When**
   each lane needs a reading (with its four tries), **Then** every lane gets the reading, none pauses, two reads start
   in total, and no lane uses more than two tries.
2. **Given** 60 lanes and every read failing, **When** each lane needs a reading, **Then** every lane pauses after its
   four tries, four reads start, and nothing is sent (the factory pauses on an unknown reading, FR-006).
3. **Given** MG_TEST_USAGE_LOCK_DIR or MG_TEST_USAGE_SHARE_DIR set, **When** the real program would read usage,
   **Then** it refuses with cli.usage.test_folder_set naming the variable, starts nothing and nothing is sent.

### Edge Cases

- A shared reading whose source time is exactly 300 s old is still used; 301 s is not.
- A shared file written while another run reads it is never seen half-written.
- A shared reading never changes how old a reading counts as: the 600 s age rule uses its source read time.

## Requirements *(mandatory)*

- **FR-001**: The usage report read MUST be stopped after 300 s (one named limit); a run waits for another run's read
  at most the limit plus the 60 s failure hold plus 30 s (390 s), so a waiting run outlasts a full read and its hold;
  a run whose wait ran out MUST start no read.
- **FR-002**: After waiting its turn, or on start, a run MUST use a shared reading when its source time is at most 300 s
  before now (also after a send), not more than 60 s in the future, for the same login, and holds valid figures; it
  keeps the shared reading's source time.
- **FR-003**: Only a successful read of the report or a finished reply's rate-limit event writes the shared reading,
  replacing it whole in one step; it holds the figures, the source time and source, a one-way fingerprint of the
  login's settings folder, and the last failed read that started (time and reason only, FR-010); no key, token, path or account
  name. The newest figure by source time counts, also when lower; an older one never replaces a newer one; at the same
  time the higher counts.
- **FR-004**: Each use of a shared reading MUST be one usage-log line marked shared, with the source read time.
- **FR-005**: A report holding Claude Code's own heading lines ("You are currently using your subscription to power your
  Claude Code usage" or "What's contributing to your usage?") and no figures MUST be a reader failure with reason
  "figures missing"; other unlabelled text keeps the suspected-model-reply result.
- **FR-006**: A failed or missing reading MUST never count as 0% and MUST never let a send start.
- **FR-008**: A finished reply's rate-limit event (weekly window utilisation, its status, its own time stamp) MUST
  settle the receipt and update the shared reading without a usage read; no five-hour window means five-hour not
  reported, never 0; a missing or malformed event, or one without a weekly window, changes nothing; the record names
  the source and marks it undocumented.
- **FR-009**: A reply's rate-limit status MUST be read as the session "rate-limit statuses" states: allowed and
  allowed_warning send by the percentage; rejected for the weekly window is cli.usage.weekly_stop; rejected for the
  five-hour window is cli.usage.five_hour_pause until its reset; rejected with no readable type, an unknown or a missing
  status gives no reading, is never shared and drops the shared reading, and the run does not end.
- **FR-014**: isUsingOverage true in any rate-limit event of a reply MUST stop the run with cli.usage.extra_usage
  (plain message: further sends could cost money), be written to the shared file, hold every run of the login for 24 h,
  and never be cleared by a later percentage.
- **FR-015**: A weekly utilization above 1 MUST count as 100%; a negative or non-finite one is malformed.
- **FR-016**: The shared file schema MUST be mg.cli_usage_shared/2; a file of any other schema is ignored.
- **FR-018**: A run MUST be charged one try for every failed read of its login since its start, its last reading or
  the login's last good read, from the shared file's running number, whether or not it looked during the hold.
- **FR-019**: A shared-file write that still fails after 2 s of retries MUST be logged (mg.cli_usage_share_write_failed/1),
  MUST not make the reading shared, and MUST leave no lane using the older file content (removed, or marked untrusted
  for at most 300 s).
- **FR-017**: The studio route's send guard MUST refuse with the same codes (extra usage, weekly rejected, five-hour
  rejected) when its reading carries them.
- **FR-010**: After a failed read that started (no answer within the limit, an exit code, no figures, a suspected
  model reply), no run of that login MUST start another usage read for 60 s.
- **FR-011**: A waiting run MUST look at the shared file at least every 250 ms and use a valid reading as soon as one
  is written; only the run holding the turn reads.
- **FR-012**: A recorded failure MUST cost each run at most one try: a run returns a given recorded failure once and
  afterwards waits for the hold to end or for a reading.
- **FR-013**: The real program MUST refuse to read while MG_TEST_USAGE_LOCK_DIR or MG_TEST_USAGE_SHARE_DIR is set
  (cli.usage.test_folder_set, naming the variable), and nothing is started or sent.
- **FR-007**: The 600 s reading age rule, the 100% weekly stop and the five-hour pause MUST stay unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: Four runs starting together make exactly 1 report read.
- **SC-002**: 0 sends happen on an unknown reading in every planted failure.
- **SC-003**: Each of the four rejected shared-file cases (stale, damaged, future-dated, other login) causes a fresh read.
- **SC-004**: Three sends with reply events make 1 usage read in all.
- **SC-005**: 60 lanes, the first read hangs and the second answers: all 60 get the reading, none pauses, 2 reads
  start, no lane uses more than 2 tries.
- **SC-006**: 60 lanes, every read fails: all 60 pause after their 4 tries, 4 reads start, and nothing is sent.
- **SC-007**: Planted events: allowed_warning at 80% sends; weekly rejected at 80% stops (cli.usage.weekly_stop);
  five-hour rejected pauses (cli.usage.five_hour_pause) and does not stop; isUsingOverage stops
  (cli.usage.extra_usage), also for a second lane through the shared file; utilization 1.02 stops; an unknown status
  sends nothing on its own figure and does not end the run; a /1 shared file is ignored.
- **SC-008**: A lane that did not look during three failures' hold starts exactly one read (4 in all, never 5); while
  another process holds the shared file open, a newer, higher reading never leaves another lane on the older figure;
  a marker older than 300 s is ignored. The expected starts stay 4 and 2, with no rerun of the tests.

## Assumptions

- The login is told apart by its settings folder (the one given to Claude Code, or the default one); two runs with the
  same folder are the same login.
- The shared reading lives beside the existing turn-taking lock in the machine's temporary folder.
- A typed reading keeps its present rule (valid 10 minutes, not after a send).
- A planted stand-in shares only when a test names the share folder, so planted runs never see each other's readings.
- Tests use the planted stand-in for Claude Code only; the real program is never run.
