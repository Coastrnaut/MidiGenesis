# Feature Specification: The song factory stops at its usage limit before the next paid song, and says so

**Feature Branch**: `spec/t1-parts` (part F, MG-4573)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4573 (Music, T1 money; decision 446, dialogue B): "Song factory stops at its usage limit before the next paid song and says so." Music's round 3
wording: "start no song the remaining usage can't finish". Ledger AC-1: at the limit no further paid song starts and the reason is said [planted].

**The gap in this version** (read in the code at e38055a034, not reproduced; the code places are in plan.md, "Code places"):

- Before each song, the factory looks at the usage figures. It stops only when the weekly figure is already at 100% or the five-hour figure is already at the
  arm's pause limit (95 unless the arm says less).
- A song started at 94% five-hour is sent, although one song of the arm has used several points before. That song can pass the limit and be cut by
  Claude Code's own limit: it is paid for and left unfinished.
- Each finished song's record already holds the usage reading before it and after it. Nothing reads them before the next song.
- When the stop does come, the message says the figure ("five-hour usage is at or above the pause limit"), not which song would have been next.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Is the estimate the largest settled use of one song or the mean? → A: The largest. A mean lets every second song pass the limit; the largest is the careful side for money, and the message says it is the largest ("the largest use of one song so far").
- Q: Does the check count only songs of this run folder? → A: Yes, of this folder and this arm. Another run's songs may be another model or effort; a shared estimate would need its own id.
- Q: Where does the first song's estimate come from? → A: An optional per-song figure in the arm (`usage_points_per_song`, pinned in the plan hash); without it, the first song is checked by the figure alone as today, and the message says "no estimate yet".
- Q: Does a five-hour headroom refusal pause or stop? → A: Pause, as the five-hour limit today (it resets) (FR-003). With `--wait-for-reset` it waits as MG-3910 does for its codes. (The weekly headroom stop of this answer is removed by the session of 2026-12-25.)
- Q: Is a person asked to start the song anyway? → A: No. There is no override; the person can raise the arm's pause limit in a new plan, which the consent then covers. An override would be a send past the limit the person approved.

### Session 2026-12-25

Autonomous run: each answer is the lead's ruling 327 (2026-12-25) on research's JPEND letter E (MG-4573 items 1-5 and 7), not a new answer of the owner.

- Q: Does the estimate also hold songs back in the weekly window? → A: No. The estimate counts for the five-hour window only. For the weekly window a song starts while the weekly figure is below 100% (owner decisions 338 and 341); `factory.usage_headroom_weekly` is removed. The weekly stop at 100% (`cli.usage.weekly_stop`) stays.
- Q: How is one song's use counted when several songs of the run were going at once? → A: Its five-hour rise (after minus before) divided by the average number of this run folder's songs going while it ran: the sum of their overlap with it in seconds, its own included, divided by its own length. A song that ran alone divides by 1; a song of length 0 gives no estimate. Songs of other folders or programs can't be seen. (The wording "at most" of this answer is replaced by "about" in the second session.)
- Q: What happens when the next song would fit with no other song going, but not beside the songs still going? → A: The run starts nothing now, waits for one of its own songs to end, reads the usage again and checks again; it isn't paused or stopped for that.
- Q: Which readings count as before and after a song? → A: A figure counts as before a song only when it was read at or before its start and at most 300 seconds earlier, and as after it only when it was read at or after its end. Otherwise the song gives no estimate.
- Q: What if the estimate alone reaches the five-hour pause limit? → A: The run pauses at once, also with `--wait-for-reset`; a reset can't help (its words: second session). `usage_points_per_song` is in five-hour points and is used for that window only. The words of a refusal are "would reach or pass the limit".

Later the same day (second session), autonomous: each answer below is the lead's ruling 356 on research's recheck of 820418b014 (faults 1-8), not a new answer of the owner.

- Q: May a reading without a five-hour figure, or one taken before the run's last song ended, answer the five-hour check? → A: No (ruling 356). Such a reading (a reply's own weekly event, or a shared reading from before the end) never answers it: before the next song the runner takes its own full usage report, not a shared one from before that end. When none can be had, the batch pauses as for a missing reading; an unknown reading never counts as 0%. A reply event without a five-hour figure is not a reading after a song either: one full usage report follows the song. This costs one usage report per song more than MG-3929 planned; the lead chose it knowingly. The command test runs with the shared reading on.
- Q: How long does a song count as going when its runner was killed? → A: A song with no end that a later runner marked in its `recovery.json` counts as going only until `recovered_at`; one that no runner marked counts until its start plus the arm's wall limit.
- Q: What does a refusal say about what was sent? → A: "cell N was not started; this song was not sent" (songs of the run that are going or done were sent). The estimate reads "about E points for one song (the largest share of one song so far; other programs on this login may be in it)", or with the arm's figure "about E points for one song (the planned use of one song)".
- Q: What does the whole-limit pause say, and when is it checked? → A: "five-hour usage F%: one song may need the whole limit L% (about E points were used while one song ran, perhaps partly by other programs); a reset does not help; make a new plan in a new folder to go on; cell N was not started; this song was not sent". It is checked before the figure check's wait, so `--wait-for-reset` never waits for it.
- Q: Is the person told about a wait for an own song? → A: Yes. The output says once per wait: "five-hour usage F% + about E points for one song fits alone but not beside N song(s) still going; cell N waits for one of them to end". Each waiting worker writes one `usage_wait_own` event per wait.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No song starts that the usage left cannot finish (Priority: P1)

**Why this priority**: a song cut by the limit is paid for and lost; this is T1 money.

**Independent Test**: a fake Claude Code route (the factory's mock program) with a scripted usage reader: after two songs that each used 4 points, the reader says 93%
five-hour; the limit is 95. The third song is not started; the run pauses and names the reason.

**Acceptance Scenarios**:

1. **Given** settled songs in this run folder and a five-hour reading where the usage left under the pause limit is smaller than one song's use, **When** the next
   send would start, **Then** nothing is sent, the run pauses, and the message names the figure, the limit, the estimate per song and the next cell.
2. **Given** usage left for at least one song, **Then** the song is sent as today.
3. **Given** `--wait-for-reset`, **Then** the run waits for the reset as today (MG-3910) and starts the next song after it, without a resend of anything.
4. **Given** a weekly figure below 100% and a weekly rise per song that would reach 100%, **Then** the song is sent (owner decisions 338 and 341); at 100% the weekly
   stop of today holds.
5. **Given** songs of the run still going and a five-hour reading where the next song fits alone but not beside them, **Then** nothing is started now; the run waits
   for one of its own songs to end, reads again and checks again, and is not paused or stopped for that; the output says so once.
6. **Given** the previous song's reply carried only its weekly event (with the shared reading on), **When** the next song would start at 93% with a 4-point
   estimate and the limit 95, **Then** the runner takes its own full reading first and nothing is sent; when no full reading can be had, the batch pauses.

### User Story 2 - The person reads why (Priority: P1)

**Independent Test**: the same run: `factory run` prints the line, `factory status` and the Run page show it, and the run's `events.log` has one `usage_headroom` event.

**Acceptance Scenarios**:

1. **Given** the stop of story 1, **Then** the command output, the status and the studio Run page say: "five-hour usage 93% + about 4 points for one song (the
   largest share of one song so far; other programs on this login may be in it) would reach or pass the limit 95%; cell 3 was not started; this song was not sent".
2. **Given** a run with no settled song yet, **Then** the first song uses the arm's planned per-song estimate when the plan names one, else no estimate (the check is
   the figure as today) and the message says "no estimate yet".

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --jobs 1 (mock Claude Code program)
INPUT     2 settled cells of 4 points each in DIR; scripted reading 93% five-hour, pause limit 95
SEES      exit 4 (paused, as every factory pause); stdout line "five-hour usage 93% + about 4 points for one song (the largest share of one song so far; other programs on this login may be in it) ... cell 3 was not started; this song was not sent"
STORED    events.log one usage_headroom event; status.tsv cell 3 pending; no attempt-1 folder for cell 3
KILL      kill after the pause line, run the same PATH again: still 0 sends for cell 3, the same line
NOT       reading 85% with the same records: cell 3 is sent (1 send), as today
TEST      cli.factory_usage_headroom (new), gate tier (product guards), runs the midigenesis_ws binary
```
```
PATH      window: studio Factory panel > Run page > Run (offscreen), same folder and reader
INPUT     as above
SEES      Run page status text names the figure, the limit, the estimate and cell 3
STORED    as above
KILL      close the window after the pause, reopen the folder: the same text, nothing sent
NOT       reading 85%: the page shows cell 3 running
TEST      gui.factory_run_page_usage_headroom (new), gate tier, drives the Run page action offscreen (MG-4572 runner when it lands)
```

### Edge Cases

- A song that ended without a usage reading after it (its receipt is not settled): it gives no estimate, it is not counted as 0, and it no longer counts as going
  (FR-001): it has ended, so it reserves nothing.
- A song still being sent (started, not yet ended): it counts as going and reserves one estimate until it ends, settled or not.
- A song that used 0 points or less (a reset between before and after): left out of the estimate.
- Several jobs: each song's rise is divided by the average number of this run's songs going while it ran (FR-002), and the check counts every song already started
  and not yet ended at that estimate, so two going songs reserve two estimates. By hand: 8 overlapping songs, each with a rise of 4, give 0.5; a five-hour figure of
  90 with limit 95 and 7 songs going is sent (90 + 0.5 x 8 = 94).
- A reading shared from before a song's end (MG-3929), or a reply's own event without a five-hour figure, is not a reading after it: one full usage report
  follows the song (FR-002). Before the next song the same holds for the reading that answers the check (FR-001).
- A runner killed during a song: a later runner marks the song in `recovery.json`; it counts as going only until `recovered_at` (FR-002).
- The estimate is not an upper limit: it is the largest share of one song so far, after division by the songs going and with whole percents, so when songs
  differ one song may use more than it (for example two songs together with a rise of 4 give 2 each, while one used 3). The text says "about" for that reason.
- An estimate that alone reaches the pause limit: the run pauses at once, also with `--wait-for-reset` (FR-003).
- Weekly figure not reported: only the five-hour figure is checked, as MG-3910/3770.
- The typed-in reading (`factory usage`): the same check.
- A rerun of one cell (`factory rerun --cell N`): the same check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before each paid song of a run on a subscription route, the factory MUST refuse to start the song when the current five-hour figure plus the per-song
  estimate times (1 + the number of songs still going) reaches the arm's pause limit. The estimate is used for the five-hour window only; for the weekly window a
  song starts while the weekly figure is below 100% (owner decisions 338 and 341; the weekly stop at 100% stays). A song is going from its start until it ends;
  a song that has ended counts no longer, also when its usage after it was not read (decision of the writer for CHK007, see Edge Cases). The usage guard stays:
  a reading that is missing or can't be read never counts as 0%. On a subscription route a reading without a five-hour figure, or one read before the last song
  of this run ended, does not let a song start: the runner first takes its own full usage report (not a shared one from before that end); when none can be had,
  the batch pauses as for a missing reading (ruling 356).
- **FR-002**: The per-song estimate MUST be the largest use of one song so far among this run folder's songs of this arm, or, before any song gives one, the arm's
  optional `usage_points_per_song` (pinned in the plan hash; in five-hour points and used for that window only); with neither, FR-001 is the figure check of today.
  One song's use is its five-hour figure after it minus its figure before it, divided by the average number of this run folder's songs that were going while it
  ran (the sum of their overlap with it in seconds, its own included, divided by its own length). A song that ran alone divides by 1; a song of length 0 gives no
  estimate. A song with no end that a later runner marked in `recovery.json` counts as going until `recovered_at`; one not marked, until its start plus the arm's
  wall limit. A figure counts as before a song only when it was read at or before its start and at most 300 seconds earlier, and as after it only when it was read
  at or after its end; otherwise the song gives no estimate. A reading without a five-hour figure is neither a before nor an after reading: when the reply's own
  event has no five-hour figure, the runner takes one full usage report after the song (ruling 356). Songs of other folders or programs can't be seen; the text
  says "about" and that other programs on this login may be in it.
- **FR-003**: The refusal MUST pause the run (exit 4, as every factory pause) with the code `factory.usage_headroom_five_hour`; with `--wait-for-reset` it waits for
  the reset as MG-3910. When the next song would fit with no other song going, the run starts nothing now, waits for one of its own songs to end, reads again and
  checks again; it isn't paused or stopped for that, and the output says once per wait: "five-hour usage F% + about E points for one song fits alone but not
  beside N song(s) still going; cell N waits for one of them to end". When the estimate alone reaches the pause limit, the run pauses at once, checked before the
  figure check's wait, so also with `--wait-for-reset`: "five-hour usage F%: one song may need the whole limit L% (about E points were used while one song ran,
  perhaps partly by other programs); a reset does not help; make a new plan in a new folder to go on; cell N was not started; this song was not sent". There is no
  weekly headroom code (`factory.usage_headroom_weekly` is removed).
- **FR-004**: The message MUST name the figure, the limit, the estimate ("about E points for one song (the largest share of one song so far; other programs on this
  login may be in it)"), the next cell, that the song "would reach or pass the limit", and "cell N was not started; this song was not sent", in the command output,
  `factory status`, the studio Run page and one `usage_headroom` event in `events.log`.
- **FR-005**: Nothing that was refused is sent later by itself except after the wait of FR-003; no uncertain send is resent; no route or key switch.
- **FR-006**: A run with readings below the limits by more than the estimate MUST behave byte for byte as today (records, events, sends), except the full usage
  reports of FR-001 and FR-002 where a reading had no five-hour figure or came from before the last song's end.
- **FR-008**: There MUST be no override that starts a refused song; the person raises the limit only in a new plan with a new consent.
- **FR-007**: The public command page docs/cli/README.md, section "Song factory: automatic usage readings (MG-3769)", MUST say that a song starts only when the
  five-hour usage left can finish it, how the estimate is made (divided by the songs going), that the weekly window stops only at 100%, and the code with its exit
  code.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `cli.factory_usage_headroom` (new), gate, binary with the mock program | the figure-only check of today (cell 3 sent at 93%) |
| FR-001 (weekly) | `cli.factory_usage_headroom`: weekly 97% with a 4-point weekly rise is sent | the weekly headroom check put back |
| FR-002 (overlap) | `core.factory_usage_estimate`: 8 overlapping songs, each rise 4, give 0.5; 90% + 0.5 x 8 with limit 95 is sent | no division by the songs going |
| FR-002 (readings) | `core.factory_usage_estimate`: a before reading over 300 s old, or an after reading before the end, gives no estimate | the reading times not checked |
| FR-003 (own song) | `core.factory_usage_estimate` / `cli.factory_usage_headroom`: fits alone, not beside the going song: waits, no pause | the run halts as before |
| FR-003 (whole limit) | `cli.factory_usage_headroom` with `--wait-for-reset`: estimate 96 with limit 95 pauses at once, also at a figure of 96 (no `reset_wait` event) | the run waits for a reset |
| FR-001 (ruling 356) | `cli.factory_usage_headroom` with the shared reading on and a reply stream with only a `seven_day` event: at 93% with a 4-point song, 0 sends; with no full reading, paused | the weekly-only reading answers the check |
| FR-002 (recovery) | `core.factory_usage_estimate`: a song with no end and a `recovery.json` beside a later 4-point song gives 4, not 2 | `recovered_at` not read |
| FR-003 (wait text) | `cli.factory_usage_headroom` `--jobs 2`: the output says "waits for one of them to end"; the later song starts at or after the earlier one's end | the wait is silent |
| FR-002 | `core.factory_usage_estimate` (new), gate: unsettled and 0-point songs left out | an unsettled song counted as 0 |
| FR-003 | `cli.factory_usage_headroom` with `--wait-for-reset` and a fake reset poll | the run sends at once after the pause |
| FR-004 | `gui.factory_run_page_usage_headroom` (new), gate, offscreen | the page shows only "paused" |
| FR-005 | kill and rerun in `cli.factory_usage_headroom`: 0 sends for the refused cell | an automatic resend |
| FR-006 | `cli.factory_usage_headroom` NOT case; the existing factory suite unchanged | records changed below the limit |
| FR-008 | `cli.factory_usage_headroom`: no option starts cell 3 at 93% | an override flag |
| FR-007 | `docs.factory_usage_headroom_text` (new), CI docs: reads docs/cli/README.md | page unchanged |
| SC-001, SC-002 | `cli.factory_usage_headroom` (93% and 85% cases) | as FR-001 and FR-006 |
| SC-003 | `cli.factory_usage_headroom` (command output and `factory status`), `gui.factory_run_page_usage_headroom` (Run page) | one of the three places shows only "paused" |

### Key Entities

- **Per-song estimate**: five-hour points that one song of this arm used, from the run's settled receipts, shared out among the run's songs going with it.
- **Headroom refusal**: the event, code and message of FR-003/FR-004.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted run, 0 sends for cell 3 at 93% with a 4-point estimate and a 95% limit (test `cli.factory_usage_headroom`).
- **SC-002**: With 85%, exactly 1 send for cell 3 (same test, NOT case).
- **SC-003**: The person reads the figure, the limit, the estimate and the cell in 3 of 3 places (output and status: test `cli.factory_usage_headroom`; Run page:
  test `gui.factory_run_page_usage_headroom`).
- **SC-004**: With 8 overlapping songs each showing a five-hour rise of 4, a figure of 90% with limit 95 and 7 songs going: 1 send (test
  `core.factory_usage_estimate`); a weekly figure of 97% with a weekly rise of 4: 1 send (test `cli.factory_usage_headroom`).

## Assumptions

- The limits stay as the owner set them: weekly 100% (decisions 338 and 341: CLI sends may run until the weekly figure reaches 100%), five-hour the arm's pause
  limit (1..95).
- MG-4047 (stop at every limit a reply names, pending) is beside this feature in part F; this feature does not change its codes.
- Same place, other ids: MG-4562 and MG-4574 (part F, same file), MG-4462 (usage hold), MG-3910 (wait for reset), MG-3929 (shared readings), MG-4563 (Run page).
- Promise texts for converge (A8): the sentence of FR-007 in docs/cli/README.md, named with `docs.factory_usage_headroom_text`.
