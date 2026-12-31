# Feature Specification: Cost per attempted and per accepted song of a factory run, with the time it took (MG-4019)

**Feature Branch**: `feat/mg-1376-4019` (spec directory `4019-mg-4019-factory-song-cost`)
**Created**: 2026-12-31
**Status**: Draft
**Input**: MG-4019, split from MG-1338 (CAP-0052 AC-2, its User Story 4). Acceptance as research replaced it on 2026-12-25: "on a
planted run of 3 songs and 4 attempts (song 1 accepted after a retry, song 2 discarded, song 3 accepted), all on the cli route, the
report shows cost per attempted song = total / 3 and per accepted song = total / 2, with p50 and p90 latency, matching the answer
key. A mock run is its own case with every cost 0." Test `backlog.cap_0052.ac02_show_cost_valid_output` [planted: cost divided by
attempts only, or local attempts left out]. Added by research for MG-2354 T019: "The outcome tally is shown where songs are planned:
the song-cost report of a factory run (MG-4019) gives the six groups over the planned songs."

## Measured today (before this feature)

- `factory accepted-cost` (MG-1376) prices every attempt of a run and gives the cost per accepted song. It does not give the cost per
  attempted song, how long the songs took, or the figures per route.
- The outcome tally of planned songs (MG-2354) is built and tested, and no command shows it. So no report says how many of the
  planned songs were kept, and which requests may have been charged without giving a song.

## Clarifications

### Session 2026-12-31 (agent's defaults, all reversible)

- Q: Which songs count as attempted? → A: Songs with at least one attempt, whatever its result. An attempt that was refused before it
  was sent counts too: the run tried that song. A planned song without an attempt does not count here; the outcome part names it.
- Q: Which songs are accepted, and what does each attempt cost? → A: Exactly as in `factory accepted-cost` (MG-1376), so that both
  reports always show the same total. This feature prices nothing itself.
- Q: What is the time of a song? → A: The sum of the times of its attempts, in whole seconds. Waiting between attempts is not
  counted.
- Q: How are p50 and p90 read? → A: By nearest rank: the value at place ceil(p/100 × n) of the sorted times. No value between two
  measured ones is made up.
- Q: Which exit code has a folder that can't be read? → A: 2, as `factory accepted-cost`. MG-1338's contract said 3; two sister
  commands with different codes for the same fault would be a trap.
- Q: Which songs are "kept" in the outcome part? → A: Delivered songs: the last attempt replied and the reply is stored whole. The
  picks don't change this. The report does not check the chart in the reply, and it says so.
- Q: In which group is a song whose reply is held for a person to read (cut off, continued, declined)? → A: Answered without usable
  music, since nobody has accepted it. The report says how many songs of this group have such a reply, so that it isn't overlooked.
- Q: Which name does a planned song have in the tally? → A: Its cell number, since two songs may have the same title.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What a song costs, honestly divided (Priority: P1)

After a run the person reads what one attempted song and what one accepted song cost, over all attempts, the local ones included.

**Why this priority**: dividing by attempts, or leaving out attempts that ran on this computer, makes a run look cheaper than it was.

**Independent Test**: a planted run with figures added up by hand.

**Acceptance Scenarios**:

1. **Given** three songs and four attempts on the `cli` route (song 1 failed, then accepted; song 2 not accepted; song 3 accepted),
   **When** the report is read, **Then** the cost per attempted song is the total over 3 and per accepted song the total over 2.
2. **Given** the same run with attempts of two routes, **Then** each route has its own line with its attempts, its cost and its time,
   and the lines add up to the run's total.
3. **Given** a run without an accepted song, **Then** the cost per accepted song is "none: no accepted songs", never 0.
4. **Given** a mock run, **Then** every cost is 0 and the report says that no model answered.

### User Story 2 - How long a song takes (Priority: P1)

The person reads the shortest, the middle (p50), the slow (p90) and the longest time of the attempts and of the accepted songs.

**Why this priority**: the acceptance names p50 and p90.

**Independent Test**: planted start and end times with a hand-made answer key.

**Acceptance Scenarios**:

1. **Given** attempts with known start and end times, **Then** count, shortest, p50, p90 and longest match the answer key.
2. **Given** an attempt without an end time, **Then** it is counted as missing and never as 0 seconds, and an accepted song that
   holds it is missing in the times of the songs.

### User Story 3 - What became of every planned song (Priority: P1)

The person reads how many songs were planned and in which of six groups each one ended: kept, answered without usable music, possibly
charged without an answer, refused before sending, cancelled, never tried.

**Why this priority**: MG-2354 T019; without it a run of 12 with 8 songs reads as 8 of 8.

**Independent Test**: a planted run with one song in each group.

**Acceptance Scenarios**:

1. **Given** a run with planned songs that were never tried, **Then** they are named as never tried and count in the share.
2. **Given** a song whose first request timed out after it was sent and whose second was refused before sending, **Then** the song
   counts as refused before sending and the first request is still listed as possibly charged, with song, failure kind and code.
3. **Given** a mock run, **Then** the share stands only together with the number of mock songs.
4. **Given** a send without a known end, or a record that can't be read, **Then** the song is possibly charged, never "refused before
   sending".

### Edge Cases

- An attempt with an unknown cost: its song and every total it enters say "at least"; at the plan's worst case they say "at most".
- An attempt whose folder is gone counts at the worst case and has no time and no known route.
- A run that still goes on: "run still going, figures so far". The song being sent now counts as possibly charged.
- A clock that went backwards (end before start): the time is missing.
- A run folder with mock and real attempts, a folder without a plan, and picks that can't be read are refused as in MG-1376.
- Zero accepted songs: the times of the songs have the count 0 and no values.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST be offered as `factory song-cost --run DIR [--picks] [--json]`. The JSON form is
  `mg.factory.song_cost/1`. An unknown option, a missing folder and every refusal of MG-1376 exit with 2.
- **FR-002**: Every cost MUST be the figure of MG-1376 for the same folder, with its "at most", its "at least" and its unit
  "USD-eq (API price estimate, not a bill)". An unknown cost MUST never read as 0.
- **FR-003**: The report MUST show the cost per attempted song = total / songs with at least one attempt, and per accepted song =
  total / accepted songs, each with its divisor. With no such song it MUST say so instead of a figure.
- **FR-004**: Every attempt MUST count, whatever its route. The report MUST show per route (`cli`, `api`, `mock`, unknown) the number
  of attempts, their cost and their time, and the attempts of the routes MUST add up to those of the run.
- **FR-005**: The report MUST show for the attempts and for the accepted songs the count, the shortest, p50, p90 and longest time in
  whole seconds, by nearest rank, and how many have no time. A missing time MUST never read as 0.
- **FR-006**: The report MUST show each attempted song with its attempts, its cost, its time and if it is accepted.
- **FR-007**: The report MUST show the outcome tally of MG-2354 over all planned songs: the six groups with their songs, the share
  kept over the planned songs, and every request that may have been charged, earlier ones included. In a mock run the share stands
  only with the number of mock songs. It MUST say how many songs answered without usable music have a reply that waits for a person.
- **FR-008**: A send without a known end MUST count as possibly charged. A failed request MUST count as not sent only when its record
  says so, or when its failure kind shows it.
- **FR-009**: The report MUST read only: it writes nothing, sends nothing, takes no lock, and leaves every byte of the folder as it
  was. It MUST show titles, numbers, failure kinds and codes only, never a prompt, an answer or a credential.
- **FR-010**: A run that still goes on MUST be named as such, and a mock run MUST say that no model answered.

### Key Entities

- **Song cost line**: song number, title, accepted or not, attempts, cost, time, attempts without a time.
- **Time summary**: count, shortest, p50, p90, longest, missing.
- **Route line**: route, attempts, cost, time.
- **Outcome tally**: MG-2354's entity over the planned songs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted run of 3 songs and 4 attempts, every figure equals the answer key added up by hand.
- **SC-002**: With the planted fault "divided by attempts only" or "local attempts left out", the test fails.
- **SC-003**: On every planted run the total equals that of `factory accepted-cost`, and the groups add up to the planned songs.
- **SC-004**: The bytes of every planted folder are the same before and after the report, and nothing is sent.

## Traceability

- AC-2 → User Stories 1 and 2, FR-001..FR-006, SC-001, SC-002. AC-2b (same bytes; an unknown cost is at least its known part) →
  FR-002, FR-009, SC-004. MG-2354 T019 → User Story 3, FR-007, FR-008.

## Dependencies

- MG-1376: its report is the source of every cost. MG-2354: its tally. MG-1338 is the parent of this split; no code of it is needed.

## Assumptions

- "Local" means attempts whose work runs as a program on this computer: the routes `cli` and `mock`. There is no separate price for
  the computer's time.
- The studio window has no part in this feature.
