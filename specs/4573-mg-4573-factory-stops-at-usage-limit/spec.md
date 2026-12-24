# Feature Specification: The song factory stops at its usage limit before the next paid song, and says so

**Feature Branch**: `spec/t1-parts` (part F, MG-4573)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4573 (Music, T1 money; decision 446, dialogue B): "Song factory stops at its usage limit before the next paid song and says so." Music's round 3
wording: "start no song the remaining usage can't finish". Ledger AC-1: at the limit no further paid song starts and the reason is said [planted].

**The gap in this version** (read in the code at e38055a034, not reproduced):

- Before each send, the factory checks the usage figures (`src/ai/factory/factory_run.cpp:1052-1072`, `checkUsage` :135-165). It stops only when the weekly figure is
  already at 100% (:159, `kCliWeeklyStopPercent`, `include/midigenesis/ai/cli_send_guard.h:25`) or the five-hour figure is already at the arm's pause limit (:161,
  `Arm::pauseLimit`, default 95).
- A song started at 94% five-hour or 99% weekly is sent, although one song of the arm has used several points before. That song can pass the limit and be cut by
  Claude Code's own limit: it is paid for and left unfinished.
- The settled records hold what each song used: `budget.usage_before` (:1074-1077) and `budget.usage_after` (:1464-1484). No check reads them before the next song.
- When the stop does come, the message says the figure ("five-hour usage is at or above the pause limit", :938, :162), not which song would have been next.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Is the estimate the largest settled use of one song or the mean? → A: The largest. A mean lets every second song pass the limit; the largest is the careful side for money, and the message says it is the largest.
- Q: Does the check count only songs of this run folder? → A: Yes, of this folder and this arm. Another run's songs may be another model or effort; a shared estimate would need its own id.
- Q: Where does the first song's estimate come from? → A: An optional per-song figure in the arm (`usage_points_per_song`, pinned in the plan hash); without it, the first song is checked by the figure alone as today, and the message says "no estimate yet".
- Q: Does a five-hour headroom refusal pause or stop? → A: Pause, as the five-hour limit today (it resets); the weekly one stops (FR-003). With `--wait-for-reset` both wait as MG-3910 does for its codes.
- Q: Is a person asked to start the song anyway? → A: No. There is no override; the person can raise the arm's pause limit in a new plan, which the consent then covers. An override would be a send past the limit the person approved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No song starts that the usage left cannot finish (Priority: P1)

**Why this priority**: a song cut by the limit is paid for and lost; this is T1 money.

**Independent Test**: a fake Claude Code route (the factory's mock program) with a scripted usage reader: after two songs that each used 4 points, the reader says 93%
five-hour; the limit is 95. The third song is not started; the run pauses and names the reason.

**Acceptance Scenarios**:

1. **Given** settled songs in this run folder and a reading where the usage left under the limit is smaller than one song's use, **When** the next send would start,
   **Then** nothing is sent, the run pauses (five-hour) or stops (weekly), and the message names the figure, the limit, the estimate per song and the next cell.
2. **Given** usage left for at least one song, **Then** the song is sent as today.
3. **Given** `--wait-for-reset`, **Then** the run waits for the reset as today (MG-3910) and starts the next song after it, without a resend of anything.

### User Story 2 - The person reads why (Priority: P1)

**Independent Test**: the same run: `factory run` prints the line, `factory status` and the Run page show it, and `events.jsonl` has one `usage_headroom` event.

**Acceptance Scenarios**:

1. **Given** the stop of story 1, **Then** the command output, the status and the studio Run page say: "five-hour usage 93% + about 4 points for one song would pass
   the limit 95%; cell 3 was not started; nothing was sent".
2. **Given** a run with no settled song yet, **Then** the first song uses the arm's planned per-song estimate when the plan names one, else no estimate (the check is
   the figure as today) and the message says "no estimate yet".

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --jobs 1 (mock Claude Code program)
INPUT     2 settled cells of 4 points each in DIR; scripted reading 93% five-hour, pause limit 95
SEES      exit 3 (paused); stdout line "five-hour usage 93% + about 4 points ... cell 3 was not started; nothing was sent"
STORED    events.jsonl one usage_headroom event; status.tsv cell 3 pending; no attempt-1 folder for cell 3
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

- A settled song with no usage_after (unsettled receipt): it gives no estimate; it is not counted as 0.
- A song that used 0 points or less (a reset between before and after): left out of the estimate.
- Several jobs: the estimate counts every send already started and not settled at its estimate, so two going songs reserve two estimates.
- Weekly figure not reported: only the five-hour figure is checked, as MG-3910/3770.
- The typed-in reading (`factory usage`): the same check.
- A rerun of one cell (`factory rerun --cell N`): the same check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before each paid send of a run on a subscription route, the factory MUST refuse to start a song when the current figure plus the per-song estimate times
  (1 + the number of started, unsettled sends) reaches the limit (five-hour: the arm's pause limit; weekly: 100%).
- **FR-002**: The per-song estimate MUST be the largest settled use (usage_after minus usage_before, per window) among this run folder's songs of this arm, or, before any
  is settled, the arm's optional `usage_points_per_song` (pinned in the plan hash); with neither, FR-001 is the figure check of today.
- **FR-003**: The refusal MUST pause the run for the five-hour window and stop it for the weekly window, with the codes `factory.usage_headroom_five_hour` and
  `factory.usage_headroom_weekly`; with `--wait-for-reset` it waits for the reset as MG-3910.
- **FR-004**: The message MUST name the figure, the limit, the estimate, the next cell and "nothing was sent", in the command output, `factory status`, the studio Run
  page and one `usage_headroom` event.
- **FR-005**: Nothing that was refused is sent later by itself except after the wait of FR-003; no uncertain send is resent; no route or key switch.
- **FR-006**: A run with readings below the limits by more than the estimate MUST behave byte for byte as today (records, events, sends).
- **FR-008**: There MUST be no override that starts a refused song; the person raises the limit only in a new plan with a new consent.
- **FR-007**: The factory guide MUST say that a song starts only when the usage left can finish it, and how the estimate is made.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `cli.factory_usage_headroom` (new), gate, binary with the mock program | the figure-only check of today (cell 3 sent at 93%) |
| FR-002 | `core.factory_usage_estimate` (new), gate: unsettled and 0-point songs left out | an unsettled song counted as 0 |
| FR-003 | `cli.factory_usage_headroom` with `--wait-for-reset` and a fake reset poll | the run sends at once after the pause |
| FR-004 | `gui.factory_run_page_usage_headroom` (new), gate, offscreen | the page shows only "paused" |
| FR-005 | kill and rerun in `cli.factory_usage_headroom`: 0 sends for the refused cell | an automatic resend |
| FR-006 | `cli.factory_usage_headroom` NOT case; the existing factory suite unchanged | records changed below the limit |
| FR-008 | `cli.factory_usage_headroom`: no option starts cell 3 at 93% | an override flag |
| FR-007 | `docs.factory_usage_headroom_text` (new), CI docs | page unchanged |

### Key Entities

- **Per-song estimate**: points of one window that one song of this arm used, from the run's settled receipts.
- **Headroom refusal**: the event, code and message of FR-003/FR-004.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted run, 0 sends for cell 3 at 93% with a 4-point estimate and a 95% limit (test `cli.factory_usage_headroom`).
- **SC-002**: With 85%, exactly 1 send for cell 3 (same test, NOT case).
- **SC-003**: The person reads the figure, the limit, the estimate and the cell in 3 of 3 places (output, status, Run page).

## Assumptions

- The limits stay as the owner set them: weekly 100% (decision 341), five-hour the arm's pause limit (1..95).
- MG-4047 (stop at every limit a reply names, pending) is beside this feature in part F; this feature does not change its codes.
- Same place, other ids: MG-4562 and MG-4574 (part F, same file), MG-4462 (usage hold), MG-3910 (wait for reset), MG-3929 (shared readings), MG-4563 (Run page).
- Promise texts for converge (A8): the guide sentence of FR-007, named with `docs.factory_usage_headroom_text`.
