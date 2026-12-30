# Feature Specification: A song batch makes one song at a time until it knows what one song uses

**Feature Branch**: `feat/mg-5323-first-song-alone`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5323 (money; ruling 527): "While there is no estimate of a song's use and the login reports a five-hour figure, a batch starts ONE song and waits
for its end before the next; without any full reading it pauses, never goes on."

**The gap today** (read in the code, not reproduced):

- Before each song the batch adds one song's estimated use to the login's five-hour figure (MG-4573). A new batch has no estimate, so it compares the figure
  alone. Up to 8 songs start together, each at 89%, say.
- With songs of 4 points each, those 8 need about 121% of the window. Claude Code cuts songs off at 100%: they are paid for and lost.
- With extra usage switched on, all 8 are already being made when the first answer shows it and the batch stops.
- When the login's full usage report can't be had, a batch without an estimate goes on with no five-hour figure at all.

## Clarifications

### Session 2026-12-29

Autonomous run: each answer is the writer's careful default under ruling 527, not an answer of the owner.

- Q: When is a song's use "known"? → A: When the plan names a planned use per song, or when a song of this run folder whose answer came in full has given a
  figure (a usage reading before it and one after it, with a rise). A song that failed, was refused or declined, was cut off (also at the output
  limit) or ran into its time limit can have used less than a whole song, so its figure alone doesn't end the one-at-a-time rule.
- Q: What happens when the first song ends without giving a figure (it took no whole second, it failed, its end is uncertain, nothing rose)? → A: Its end gives
  no room to the others. Exactly one waiting song starts next, alone, after a new reading; the rest go on waiting. This repeats until the use is known or the
  batch ends, pauses or stops.
- Q: The songs before used less than one whole percent, so no rise shows. → A: Then the use isn't known, and the songs go on one at a time. After a few
  such songs the figure moves by one and gives the estimate.
- Q: Does the figure of a failed or cut-off song count for anything? → A: Yes: it is added to the login's figure before the next song (MG-4573), beside a planned use when it
  is the larger number. It never allows songs side by side and never lowers a planned use.
- Q: The login shows no five-hour figure at the start. Does the first song go alone too? → A: Yes (ruling 531): the figure may come only with the first message. When a
  song has come in full and the full report still shows none, the login counts as one without it, and the batch goes on as before this feature.
- Q: The plan or the folder tells the use of one song, but the full report shows no five-hour figure. Does the batch pause, as in MG-4573? → A: No longer (ruling 533). It could
  pause without an end, because the figure may come only with a message. It makes one song at a time, each after a new full report, until a figure appears. A report that can't be read still pauses it.
- Q: Which number counts while no song has come in full with a figure, the plan's or that of a failed song? → A: The larger one (ruling 531). A failed song can have
  used a part of a song only, so its small figure must not make room for more songs than the plan's number does. A larger figure of a failed song still counts.
- Q: Who looks again when a song has ended? → A: Every waiting job, after each ended song.
- Q: What is a full reading? → A: The login's own usage report taken for this check, or the figures the person typed in. A reply's own event and a reading
  shared by another song or batch are none when they carry no five-hour figure.
- Q: How long can the others wait for the first song? → A: No longer than that song's own time limit in the plan (MG-3668 ends it there) and the reading after it. No
  limit of its own is added.
- Q: Does `factory status`, asked in another window, tell of the wait too? → A: No. It shows one song being made and the others pending, as for every wait of the
  batch; the run's log has the event. The words come where the batch was started.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The first song goes alone (Priority: P1)

A person starts a batch of songs on their Claude subscription and leaves "songs at once" at its default of 8. The first song is made alone. When it has ended,
the batch knows what one song takes and goes on as the usage left allows.

**Why this priority**: songs that the five-hour limit cuts off are paid for and lost. This is money.

**Independent Test**: a stand-in for Claude Code, 89% five-hour, songs that take 4 points, the pause limit 95, "songs at once" not named: exactly one song is
started; after it the report says 93% and the batch pauses.

**Acceptance Scenarios**:

1. **Given** a new batch without a planned use per song, 89% five-hour, the limit 95 and the default number of songs at once, **When** the batch starts, **Then**
   one song is sent; **When** that song has ended and the report says 93%, **Then** no other song is sent and the batch pauses with the reason of MG-4573.
2. **Given** the same at 10%, **When** the first song has ended with a rise of 4, **Then** up to 8 songs go side by side as the usage left allows (MG-4573).
3. **Given** a planned use per song in the plan, **When** the batch starts, **Then** it goes on exactly as today, side by side from the first song on.
4. **Given** the login's full report has no five-hour figure, **When** the batch starts, **Then** the first song goes alone too; **When** a song has come in full and the
   report still has no such figure, **Then** the batch goes on as today, side by side.
5. **Given** the first song failed, was cut off or ran into its time limit, **When** it has ended, **Then** the next song goes alone too, and so on until one song
   that came in full has given a figure.
6. **Given** a batch that is started again and whose folder already holds a song that came in full with its figure, **When** it starts, **Then** no song has to go
   alone.

---

### User Story 2 - No reading, no song (Priority: P1)

When the login's usage can't be read before a song, the batch pauses. It never goes on without a figure.

**Why this priority**: the same money. An unknown figure can be 99%.

**Independent Test**: a stand-in whose shared reading has only the weekly figure and whose full report can't be had: nothing is sent, the batch is paused.

**Acceptance Scenarios**:

1. **Given** no estimate and only a reply's weekly figure, **When** the full usage report can't be had (it fails, gives nothing or breaks off with an error),
   **Then** nothing is sent and the batch pauses with the reason `factory.usage_unknown`.
2. **Given** the same with "wait for the reset" chosen, **Then** the batch waits and asks again as for any missing reading today, and sends nothing meanwhile.
3. **Given** a full report that comes, with the weekly figure only, **Then** scenario 4 of story 1 holds.

---

### User Story 3 - The person reads why only one song is being made (Priority: P2)

**Why this priority**: 8 songs at once were chosen and one is being made; without a word that looks like a fault.

**Independent Test**: the first batch of story 1 at the command line and in the studio's song factory: the line is there while the first song is made.

**Acceptance Scenarios**:

1. **Given** the first song goes alone, **When** another song could start, **Then** the command says once, and the studio's song factory shows while it lasts:
   "Only one song is being made for now: this run can't tell yet how much of your five-hour usage one song takes. Cell 2 waits until that song has ended."
2. **Given** several songs are being made already when the rule begins to hold (the login showed no five-hour figure before), **Then** it says "No further song
   starts for now: this run can't tell yet how much of your five-hour usage one song takes. Cell 5 waits until the 4 songs that are being made have ended."
3. **Given** the wait is over, **Then** the studio shows its usual text again.
4. **Given** the person stops or pauses the batch during the wait, **Then** the wait ends at once and no other song starts; the song that is being made ends
   as today.

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage (no --jobs; stand-in for Claude Code)
INPUT     a new run folder with 7 songs; reports 89% before the first song, 93% after it; the pause limit 95; no planned use per song
SEES      the line of story 3, once; then exit 4 with MG-4573's line for cell 2
STORED    cells/001/attempt-1 only; one usage_wait_own event; cells 2 to 7 pending
KILL      end the program while the first song is made, start it again: cell 1 isn't sent again by itself, cell 2 goes alone
NOT       the same with usage_points_per_song 0.5: 8 songs at once are allowed from the start
TEST      cli.factory_first_song_alone (new), gate tier, runs the midigenesis_ws binary
```
```
PATH      window: studio, song factory, Run page > Run (offscreen), songs at once as preset (8)
INPUT     a plan of 3 songs, a stand-in route that holds the first song, 89%
SEES      the line of story 3 while the first song is made; "Running..." or the result line after it
STORED    one attempt folder until the first song has ended
KILL      covered by the command's path (same runner, same folder)
ALSO      a login without a five-hour figure: the same line for the first song, then the other songs, no line
TEST      test_factory_first_song_alone (new), gate tier, offscreen
```

### Edge Cases

- **A planned use per song**: the use is known from the start. Once a song has come in full with a figure, the folder's largest figure counts instead, as in MG-4573.
- **A song fails early beside a planned use**: planned 4 points, limit 95, 80%, three songs going; one fails, its share is 0.3 points. The plan's 4 points still count, so
  three songs go at once and not eight. A failed song with 6 points counts with 6.
- **"Songs at once" is 1**: nothing changes; songs go one after another anyway and nothing is said.
- **The first song ends without a figure** (it took no whole second, it took 0 points, the window was reset meanwhile, its end is uncertain): it makes no room for
  the others. One song goes next, alone; the others go on waiting.
- **The first song is refused before it reaches Claude** (a hold, a changed program): nothing was used. What the refusal does to the batch stays as today; if it goes
  on, the next song goes alone.
- **The first song ends at a usage limit**: the batch pauses or stops as today (MG-4047, MG-3910).
- **The first song runs into its time limit**: it may have used less than a whole song, so the next goes alone. A batch in which every song runs into its time limit
  goes one song at a time to its end. Its figure counts for the headroom of the next song, beside a planned use only when it is the larger number.
- **The usage after the first song can't be read**: the batch stops as today for a missing reading after a song.
- **A batch started again**: figures of songs in the folder count, however old they are, as in MG-4573. A song that a killed runner left behind gives no figure.
- **A shared reading from before the program was ended**: 60% was read, eight songs started, the program was ended, and the batch is started again within five minutes. The 60% don't
  hold those eight songs. The batch reads a new full report first; without one it pauses (FR-012).
- **A song that is still being made when another runner takes the folder** (the old runner's lock wasn't renewed for 120 seconds, for example because the program hangs, MG-3675): the
  new runner doesn't see it going and starts its own first song. So two songs at most can go then without a known use. The old runner starts nothing more.
- **Several batches on one login** (several folders or programs): each batch sees only its own songs, so each can have one first song under way: N batches, N songs without a
  known use, not N times eight. The guide says so and advises to start one batch, let one song come in full, and then start the next.
- **Extra usage**: the first answer that shows it stops the batch as today (MG-3929). With this rule one song is under way at that moment, not eight.
- **A login without a five-hour figure at the start and with one later** (Claude may start the window with the first message): the first song goes alone. When the figure is there
  after it, the next song goes alone too and gives the use. When it comes only later, while songs go side by side, no further song starts until all of them have ended or one
  gave a figure.
- **A song is booked and had to wait for the run's lock**: its usage is asked again (MG-5245). When other songs are going then and no estimate exists, it isn't sent
  and the batch pauses as in MG-4573, because a booked song never waits for another one. Its booking is taken back once, as in MG-4858, so it costs nothing and the
  next start (or the same batch after its wait for the reset) sends it, once.
- **Typed-in figures** (`factory usage`): one start per reading, as today. Typed figures without a five-hour figure are treated as a full report without one (FR-005).
- **Offline songs, a stand-in route or the paid API**: no subscription window, so nothing changes.
- **The first song takes very long**: the others wait at most until its time limit ends it, plus the reading after it.
- **A quiet time, STOP, PAUSE or a lost lock during the wait**: they hold as in MG-4573's wait for an own song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While the use of one song isn't known (FR-002), a batch on a subscription MUST start a song only when no other song of the batch is
  being made; FR-005 names the one exception. Otherwise the song waits until the songs under way have ended and their usage has been read; then every check
  before a send is made again, with a new reading. Every waiting job makes these checks again each time a song under way ends, because that song can make the use known. A song that is
  booked already never waits for another one: it isn't sent, its booking is taken back once, it stays to be sent, and the batch pauses with
  `factory.usage_headroom_five_hour`; the message says that the next start sends it. When its attempt folder can't be removed or the log can't be written, the attempt
  stays as refused with cost 0, and the message names Rerun instead.
- **FR-002**: The use of one song is known when the plan names a planned use per song, or when at least one song of this run folder whose answer came in full (also
  one whose joined text is held for the person to look at) gave a figure by MG-4573's rules. Failed, refused, declined, cut-off and timed-out songs don't make
  it known, also when their record says "held".
- **FR-003**: Once the use is known, MG-4573's check MUST decide alone: how many songs go side by side, the wait for an own song, the pause. While no song of the folder
  has come in full with a figure, the larger of the planned use and the folder's figure MUST count. When a song ends, every job that waits for an own song MUST look again.
- **FR-004**: (No full reading. FR-005 is the other case: a full reading is there.) When the reading before a send has no five-hour figure, or is older than the end of the batch's last song, and no full usage reading can be had, the
  batch MUST pause with `factory.usage_unknown` and send nothing, with or without an estimate. It MUST NOT go on with an unknown figure. With "wait for the
  reset" it waits and asks again as for any missing reading.
- **FR-005**: When the full reading is there and has no five-hour figure, and there is no estimate (neither a planned use nor a figure of the folder), the batch MUST make
  one song at a time as in FR-001 until a song of this run folder has come in full and the login showed no five-hour figure after it either. From then on the login
  counts as one without that figure: songs go side by side and only the weekly stop holds (MG-3770), for as long as the full reading has no such figure. With an estimate
  the batch MUST make one song at a time, each after a new full reading, until a five-hour figure appears (ruling 533; MG-4573 paused here), because a known use can't be compared
  with an unknown figure. It says so: "your usage report shows no five-hour figure, so this run can't tell whether another song still fits".
- **FR-006**: The person MUST be told once per wait, with the words of story 3, in the command's output, and in the studio for as long as the wait lasts. Waiting
  jobs don't repeat the line. One `usage_wait_own` event per wait is written to the run's log.
- **FR-007**: The rule MUST NOT be a setting: "songs at once" stays the most songs at once; there is no option that lets several first songs go. The way to go side by
  side from the start is a planned use per song in the plan the person approves.
- **FR-008**: Nothing is sent twice, nothing is resent, and no other route or key is used because of a wait or a pause of this rule. A stop, a pause, a lost lock or a
  halt set by another song ends the wait at once.
- **FR-009**: A batch whose use is known and whose readings have a five-hour figure MUST write the same kinds of records and events and send the same songs as before, each once.
  Only this differs: the changes of FR-003 (who looks again, which number counts), and MG-4573's line "fits alone but not beside ..." is printed once for each waiting song.
- **FR-010**: The command page (docs/cli/README.md, "Song factory: automatic usage readings") MUST say that the first song goes alone, until when, how a
  planned use per song changes that, that a batch without any full reading pauses, and what several batches on one login do.
- **FR-011**: `factory plan` and `factory ask` MUST print the planned use per song when the arm names one, because it switches the first song alone off, and MUST say below 1
  that this is less than one whole percent and what follows when a song takes more.
- **FR-012**: A batch that is started again MUST NOT take a shared reading from the second of the last song's start in this folder, or from before it: a new full reading is
  read, and without one the batch pauses (FR-004).

### Tests and planted faults

A plant goes in only after the owner's own yes. "Today" means the code before this feature.

| Req | Test (where it runs) | Red without the feature / plant |
|---|---|---|
| FR-001, SC-001 | `cli.factory_first_song_alone`, gate: no `--jobs`, 89%, 4 points, then 93%: one attempt folder | today: up to 7 songs are sent |
| FR-001 | `core.factory_first_song_alone`, gate: default jobs, a held first song: one send while it is held | today: 3 sends |
| FR-001, a booked song | `core.factory_held` ("MG-5323 booked, use unknown"): song 1 showed no five-hour figure, song 3 is booked beside song 2 and waits for the lock, then the figure comes: 0 sends for it, one refusal, the booking back once, paused with the reason; the next start sends it once; with "wait for the reset" the same batch does | today: song 3 is sent beside song 2; with the refusal alone: the next start doesn't send it |
| FR-002 | `core.factory_first_song_alone`: the first song fails, is cut off, times out, takes no whole second, shows no rise: the second goes alone, the third still waits; a full song: side by side | today: side by side |
| FR-002 | the same: planned use; a folder with a finished song: side by side at once | plant: the plan's number not asked |
| FR-003 | `cli.factory_first_song_alone`: after the first song, 10%: the others overlap | plant: always one at a time |
| FR-004 | `core.factory_first_song_alone`: no estimate; the full reading throws, is missing, is refused: 0 sends, `factory.usage_unknown` | today: sent, for the first two |
| FR-001, FR-003, SC-003 | the same ("all-at-once"): five jobs, four of them waiting: after the first song all five make a song, without and with a planned use | the first build of this feature: one song at a time to the end |
| FR-003 | `core.factory_usage_estimate` (planned 4: a failed song of 1 gives 4, of 6 gives 6, a whole one of 3 gives 3); `core.factory_first_song_alone` ("failed-beside-planned": 80%, 4 points, one song fails early: three at once, not eight) | today: 0.3 points count, more than three at once |
| FR-005 | `core.factory_first_song_alone` ("no-five-hour-figure"): a full reading with the weekly figure only: one song at a time until one has come in full, then side by side; the same when the first one fails; started again: side by side; `test_factory_first_song_alone` | today: side by side from the start |
| FR-006 | both tests: the line once; `test_factory_first_song_alone`: shown while the first song is made, gone after it | today: no line |
| FR-007 | `cli.factory_first_song_alone`: `--jobs 8` named: still one | plant: a named number switches the rule off |
| FR-008 | `core.factory_first_song_alone`: STOP during the wait: no second send | plant: the wait doesn't look |
| FR-009 | the tests of MG-4573 as they are; `core.factory_first_song_alone` ("side-planned") and `cli.factory_first_song_alone` (planned use) | green today; plant: the rule holds also when the use is known (one song at a time) |
| FR-011 | `cli.factory_first_song_alone`: the plan names 0.5 with the note, 4 without it, and nothing without a planned use | today: no line |
| FR-012 | `core.factory_first_song_alone` ("old-shared-figure"): started again with a shared figure from the second of the song's start: 0 sends without a new report; with one, it decides | today: sent on the old figure |
| FR-005, ruling 533 | `core.factory_first_song_alone` ("known-use-no-figure", planned and from the folder): one song at a time, each after a new report, then side by side once a figure is there; ("known-use-old-typed-figures"): still paused | before: paused with `factory.usage_unknown`; the last one is green there too, plant: `tooOld` left out |
| FR-010 | `docs.factory_usage_headroom_text` (its text part extended) | today: the page says a batch without an estimate goes on |

### Key Entities

- **Use of one song**: MG-4573's estimate in points of the five-hour window, now with the answer whether a song that came in full (or the plan) stands behind it.
- **Wait for the first song**: the state of a job between "another song could start" and "the songs under way have ended".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At 89% with 4-point songs, the limit 95 and the default number of songs at once, exactly 1 song is started before the first one has ended, and 1 in all.
- **SC-002**: In 3 of 3 cases without a usable full reading (it breaks off with an error, gives nothing, is refused), 0 songs are sent and the batch is paused.
- **SC-003**: After the first full song at 10% with a rise of 4, a batch of 8 songs has more than one song under way.
- **SC-004**: The person sees the reason for one song at a time in 2 of 2 places (command output, studio) while the first song is made, once per wait.
- **SC-005**: With a planned use per song and a five-hour figure the number of songs at once is the same as before, unless a failed song's smaller figure would have raised it. On a login without a
  five-hour figure it is the same as before from the first song on that has come in full.

## Assumptions

- The rule replaces one sentence of MG-4573 FR-002 ("with neither, FR-001 is the figure check of today") and the guide's "Without an estimate there is nothing to
  check". The rest of MG-4573 stays, also its limits: the estimate is no upper limit, and other programs' use can be in it.
- The cost is time: the first song isn't overlapped by others. No paid batch runs before this feature is on main (ledger note).
- A rule for all batches of one login is out of scope; the login-wide reading (MG-3929) doesn't tell who has a song under way.
- A failed song's figure no longer takes the place of a larger planned use (ruling 531). This changes MG-4573, where any figure of the folder replaced it.
- Whether Claude's usage report leaves the five-hour figure out before the first message of a window wasn't checked against a real report. The rule holds either way.
- On a login that never shows a five-hour figure, a batch with a planned use makes one song at a time to its end (ruling 533). Without a planned use it goes side by side after its first
  whole song (ruling 531). The person can leave the number out of the plan.
- Without a five-hour figure nobody can tell whether even one song fits. So one song can pass the limit then, never two or more at once.
- A planned use that is too small (0.1) lets as many songs go as it says. The person approves it in the plan, where it is printed (FR-011).
