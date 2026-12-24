# Feature Specification: Each song of a batch asks the usage hold again right before its start

**Feature Branch**: `spec/t1-parts` (part F, MG-4462)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4462 (MONEY; reader of MG-4321): "A song of a batch asks for the usage hold again right before its start (src/qt/factory_cli_route.cpp)."
Predecessor MG-4321 (AC-3: the usage hold is asked again directly before the start, for the studio's own sends). Ledger AC-1: each song of a batch reads the
usage hold right before its start and stops when it is over [planted: hold read once at batch start].

**The usage hold**: the login's stored hold (`CliStudioRoute::storedUsageHold`, `src/qt/cli_studio_route.cpp:1060-1092`): after Claude Code reported extra usage,
sends of this login are held for 24 hours (`cli.usage.extra_usage`), also when figures are typed in; another lane's note beside the state file holds them too
(MG-4198).

**The gap in this version** (read in the code at e38055a034, not reproduced):

- The factory asks the hold only inside its gate, and only when the figures are typed in: `if (!opt.usage && opt.usageHold)` (`src/ai/factory/factory_run.cpp:1061-1065`).
  With `--auto-usage` it is never asked.
- Only the studio's Run page installs the hold (`src/gui/factory_run_page.cpp:307`, `studio_shell.cpp:1539-1542`). The command `factory run` never does
  (`src/cli_ws/factory_host.cpp:46-89` builds the route without it).
- The gate runs before the send; the route then runs the program check, which may ask Claude Code for its version and help (`factory_cli_route.cpp:31-34`,
  MG-4116), and only then starts. The last look before the start (`beforeStart`, :50-54) checks Offline only. A hold set by another lane during that time is not seen.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Is the gate's own check of the hold kept as well? → A: Yes, and widened to `--auto-usage`: the gate's check stops the run early (before a program check), the route's check is the last look. Two looks at the same hold, one code.
- Q: Does a hold stop or pause the run? → A: Stop, as today for `cli.usage.extra_usage` (factory_run.cpp:1064): extra usage costs money and lasts 24 hours; the person starts again after it.
- Q: Where does the command line find the login's usage state? → A: In the same folder the studio's Claude Code route uses for this login (`usageShareFolder`), through the same reader; the command line adds no new folder or setting.
- Q: Is the refused song's attempt folder made? → A: Yes, as for other route refusals before a start: an attempt with state `refused` and the code, so the person sees which song was held; it is not "uncertain" and is never resent by itself.
- Q: Does the hold check read any credential? → A: No. It reads only the usage state and notes, as the studio route; Claude Code's stored credentials are never read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hold set during a batch stops the next song (Priority: P1)

**Why this priority**: a song sent while the login is on extra usage costs money the person did not approve.

**Independent Test**: fake program, `factory run --auto-usage`, 3 cells; after cell 1, the test writes an extra-usage mark into the login's usage state: cell 2 is not
started; the run stops with `cli.usage.extra_usage`.

**Acceptance Scenarios**:

1. **Given** a hold that appears after a song, **When** the next song would start, **Then** the route asks the hold right before the program starts and refuses; the
   run stops with `cli.usage.extra_usage` and names the hold's end time; nothing was sent.
2. **Given** a hold that appears while the program check of the next song runs, **Then** it is still seen (asked after that check).
3. **Given** no hold, **Then** the song is sent as today.

### User Story 2 - The command line and the studio ask the same hold (Priority: P1)

**Independent Test**: the same run from `midigenesis_ws factory run` and from the studio's Run page (offscreen): both refuse cell 2.

**Acceptance Scenarios**:

1. **Given** `factory run` on the command line, **Then** the route has the same hold as the studio's (the login's usage state), with `--auto-usage` and with typed figures.

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --fake-claude FAKE
INPUT     3 cells; after cell 1's end, the test writes an extra-usage mark into the login's usage state folder
SEES      exit code of a stop; line naming cli.usage.extra_usage, the hold's end time and "nothing was started"
STORED    cells/002/attempt-1/record.json refused with cli.usage.extra_usage (or no attempt folder); the fake's start count 1
KILL      kill after the refusal and run again: still refused, start count 1
NOT       no mark: 3 starts
TEST      cli.factory_hold_before_start (new), gate tier, runs the midigenesis_ws binary
```
```
PATH      window: studio Factory panel > Run page > Run (offscreen), same folder and mark
INPUT     as above
SEES      the Run page status names the hold and its end
STORED    as above
KILL      close and reopen the window: the same text, start count 1
NOT       no mark: 3 starts
TEST      gui.factory_run_page_hold (new), gate tier, offscreen (MG-4572 runner when it lands)
```

### Edge Cases

- The hold cannot be read (state file unreadable): treated as a hold (`ai::kUsageStateUnreadableCode`, as the studio route, FR-005 of MG-4198): unknown is never "no hold".
- Two jobs: each send asks right before its own start.
- A hold that ends during the run: the next song is sent; nothing refused earlier is sent again by itself.
- The mock route: no hold (no login).
- `--wait-for-reset`: an extra-usage hold is a stop, not a wait.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The factory's Claude Code route MUST ask the login's usage hold in its last check before the program starts (after the program check), for every song.
- **FR-002**: A hold MUST refuse the song with its own code and message (nothing started) and stop the run; an unreadable state MUST count as a hold.
- **FR-003**: The hold MUST be asked with `--auto-usage` and with typed figures alike.
- **FR-004**: `factory run|rerun|interleave` on the command line MUST install the same hold as the studio's Run page.
- **FR-007**: The gate's own check MUST stay and also run with `--auto-usage`; the refused song gets an attempt with state `refused` and the hold's code; the check reads no credential.
- **FR-005**: Nothing refused is sent later by itself; no route or key switch.
- **FR-006**: With no hold, records and sends MUST be as today.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `cli.factory_hold_before_start` (new), gate, binary with the fake program, mark after cell 1 | the hold of today (not asked with --auto-usage) |
| FR-001 | same test: the mark written during the program check (fake's help answer held) | the hold asked before the program check |
| FR-002 | same test: an unreadable state file | unknown treated as no hold |
| FR-003 | same test with typed figures | |
| FR-004 | `gui.factory_run_page_hold` (new), gate, offscreen; the command-line test above | the command line without a hold (today) |
| FR-005, FR-006 | kill and rerun; NOT case; `cli.factory_auto_usage` unchanged | an automatic resend |

### Key Entities

- **Usage hold**: the login's stored hold (extra usage, a lane's note, an unreadable state), as `storedUsageHold` gives it.

## Success Criteria *(mandatory)*

- **SC-001**: With a mark after cell 1, the fake program starts exactly 1 time out of 3 cells.
- **SC-002**: With the mark written during the next song's program check, 1 start.
- **SC-003**: Command line and studio give the same refusal code in 2 of 2 paths.

## Assumptions

- MG-4321 (pending) brings AC-3 for the studio's own sends; this feature is its batch reader and uses the same stored hold.
- Same place, other ids: MG-4573, MG-4562, MG-4574 (part F), MG-4227 (Offline in beforeStart), MG-4198, MG-3929 amendment 001, MG-4108.
- Promise texts for converge (A8): the factory guide's sentence on extra usage names `cli.factory_hold_before_start`.
