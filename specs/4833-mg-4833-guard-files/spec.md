# Feature Specification: Files that guard money or an approval are never guessed

**Feature Branch**: `feat/mg-4833-guard-files-2` (id MG-4833, spec folder `specs/4833-mg-4833-guard-files`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4833, ruling 294: "a file that guards money, consent or approval is never guessed. If it can't be read, or it is missing
while other records show that it existed: paid sends stop, and the message names the file and what the person can do; nothing is
written over it; the program goes on only after the person has decided, and that decision is recorded. A file that was never there on a
first start stays 'nothing spent'." Sources: reading reports SWEEP-S (S-1, S-3, S-5, S-6, S-7) and R287 (rows 1 to 5).

## Background (facts at 9c3edf840f)

- The studio's Claude API route keeps a cost record, `claude-api/budget-journal.jsonl`. When it is gone, a new one starts at 0 and the
  cost limit has its full room again, although `projects/*/calls.jsonl` beside it still lists the paid calls
  (`src/ai/api_verb_route.cpp:333`).
- Damaged lines of that record are left out of the sum (`src/ai/budget_journal.cpp:270-345`): one damaged amount gives 3.00 USD
  instead of 3.40 USD.
- A damaged line in a song's list of calls is skipped (`readLines`), so a call that was already resent can be resent again.
- `cli-route.json` keeps the person's cap on Claude Code calls and their count. MG-4793 refuses a file that cannot be read. A file that
  is gone still means "no cap, 0 calls".
- A song batch keeps its cost cap in `run.json`, one `record.json` for each attempt and the pilot's release in `release.json`. A cap that
  is not a number means "no cap"; a missing record costs 0 and hides a session limit or a safety stop; any `release.json`, also an empty
  one, releases the batch (R287 rows 1 to 5).

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: With how much does a new cost record start after the person's decision? → A: With the earlier calls that are still known, each at its cost or its worst case, and never less than the old record still shows. Too much booked is safe; the person can raise the limit.
- Q: What is the person's decision for a batch with a lost attempt record? → A: Approving the plan again. It is a step the person knows, it is recorded in the approval, and it lists the lost records it covers.
- Q: Can the person also decide away an unknown safety stop? → A: No. Such a song is never sent again as it is; a new plan with other words is the way out.
- Q: Does a torn last line stop everything after a computer crash? → A: No for the cost record: the send had not started when its line was torn, and an amount that can be read counts. Yes for a resend, because the lost line may be the answer.
- Q: Who may decide while a second program works on the same file? → A: Either. The decision is recorded under a lock; the second one finds the new file and uses it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My spending limit survives a lost cost record (Priority: P1)

The person set a cost limit for the Claude API and used part of it. The cost record is lost or damaged. The next send stops, the person
reads which file it is and what they can do. They put a copy back, or they start a new record that counts the earlier calls.

**Why this priority**: today the full limit is there again, and nobody is told.

**Independent Test**: send two songs with a stand-in for the provider, remove or damage the record, start again and send.

**Acceptance Scenarios**:

1. **Given** two recorded calls and no cost record, **When** the person sends, **Then** nothing is sent, no new record is made, and the
   message names the file and both ways out.
2. **Given** scenario 1, **When** the person starts a new cost record, **Then** the decision is recorded, the earlier calls count at
   their cost, or at their worst case when the cost is not known, and a send that does not fit into the rest is refused.
3. **Given** a cost record whose first line or an amount cannot be read, **When** the person sends, **Then** scenarios 1 and 2 hold, and
   the damaged file is kept under another name.
4. **Given** a cost record with a damaged line whose request is still named with its amount in another line, **When** the room is
   asked for, also by a second program, **Then** that amount counts once.
5. **Given** a first start without any record, **When** the person sends, **Then** it works as today.

### User Story 2 - My call cap survives a lost settings file (Priority: P1)

The person's Claude Code settings file is gone, or it cannot be read. Claude Code stays off until they put it back or press "Start with
new settings".

**Why this priority**: a lost cap means calls that count against the person's plan.

**Independent Test**: use up a cap, remove the file, start again, try to turn Claude Code on.

**Acceptance Scenarios**:

1. **Given** no settings file and a usage log, a proof budget or a recorded call, **When** the studio starts and the person turns Claude
   Code on, **Then** it stays off and the message names the file.
2. **Given** scenario 1 or an unreadable file, **When** the person presses "Start with new settings" once, **Then** they read what is
   lost and nothing changes; **When** they press it again, **Then** the decision is recorded, an unreadable file is kept under another
   name, and new settings are saved with Claude Code off.
3. **Given** a second program that takes the file away after Send was pressed, **When** Claude Code is about to start, **Then** nothing
   starts and no new file appears.
4. **Given** a file that can be read again, **When** the person presses "Start with new settings", **Then** nothing is replaced.

### User Story 3 - A call is never resent twice (Priority: P2)

**Why this priority**: it needs a damaged line and a resend, but it costs a second paid call.

**Independent Test**: resend an uncertain call, damage the line that says so, resend again.

**Acceptance Scenarios**:

1. **Given** a song's list of calls with a damaged line, **When** the person resends a call, **Then** nothing is sent and the message
   names the file.
2. **Given** scenario 1, **When** the person sends a new request, **Then** it is sent under a number that was never used.

### User Story 4 - A song batch never forgets its cap, its records or its release (Priority: P1)

**Why this priority**: a batch sends many songs without asking again.

**Independent Test**: plan a batch with a cap, send one song, spoil one file, start again.

**Acceptance Scenarios**:

1. **Given** a cap that is not an amount above 0, or a plan without the cap that the approval names, **When** the batch starts, **Then**
   nothing is sent and the message names the plan file.
2. **Given** a missing or unreadable attempt record, **When** the batch starts, **Then** nothing is sent until the person approves the
   plan again; that approval lists the lost record, and its unknown cost counts at the planned worst case.
3. **Given** scenario 2 and another record lost later, **When** the batch starts, **Then** the person is asked again.
4. **Given** a song whose record or stream cannot tell whether a safety check stopped it, **When** the person reruns it, **Then**
   nothing is sent, also after a new approval.
5. **Given** a release that does not say who released the batch and when, **When** the batch goes on after the pilot, **Then** nothing is
   sent until the person releases it again; the old file is kept.

### Edge Cases

- The file is gone and nothing else is there: a first start, as today.
- The folder with the calls cannot be listed: it is not known, so it counts as "there was one".
- The decision cannot be recorded, or the old file cannot be kept under another name: nothing changes and nothing is sent.
- The file comes back while the person decides: it counts, and nothing is replaced.
- A torn last line of the cost record (the computer stopped while writing): what it was for was never sent, so without an amount it is
  no reason to stop. An amount that it names counts, as today.
- A torn last line in a song's list of calls: it stops a resend, not a new request.
- An older MidiGenesis that is already installed keeps today's behaviour.

## Requirements *(mandatory)*

Sentences a person sees are marked in Owner texts and wait for the owner's yes.

### Functional Requirements

- **FR-001**: Every guarded file MUST be read as one of four states: never there, readable, unreadable, gone. It is gone when it is
  missing and another record shows an earlier use, or when that cannot be told. Plant F6: a missing file is always a first start →
  `core.guard_file` red.
- **FR-002**: While a guarded file is unreadable or gone, the sends it guards MUST be refused with 0 provider calls and 0 programs
  started, and the file MUST NOT be written, replaced or created.
- **FR-003**: The refusal MUST name the file's full path, what is wrong and what the person can do.
- **FR-004**: The program MUST go on only when the file can be read again or after the person's decision. The decision MUST be recorded
  before anything changes, and an unreadable file MUST be kept under another name.
- **FR-005**: The Claude Code settings file counts as gone when this window has seen it, when a decision about it is recorded, or when
  the usage log, the proof budget or a recorded call of a song shows an earlier use. Plant G1: ask for none of these →
  `goneWithEarlierRecords` red.
- **FR-006**: "Start with new settings" MUST be offered only while the settings file is unreadable or gone, MUST say on the first press
  what is lost, and MUST act on the second press only. Plant G2: act on the first press → `startWithNewSettings` red.
- **FR-007**: The Claude API's cost record counts as gone when a call of any song or a decision about it is recorded. Plant G3: make a
  new record at 0 → `core.api_verb_route` red.
- **FR-008**: A new cost record after a decision MUST start with the earlier calls that are still known, each at its cost or, when
  that is not known, at its worst case, and with no less than the old record still shows. Plant G4: start at 0 → `core.api_verb_route`
  red.
- **FR-009**: A damaged line of a cost record MUST count with any amount it still names, once for each request. When no amount can be
  read, every new reservation MUST be refused until the person decides. Plant G5: count only reservations, as today →
  `core.budget_journal_faults` red.
- **FR-010**: A resend MUST be refused with `route.api.calls_unreadable` while the song's list of calls has a line that cannot be read.
  Plant G6: skip such lines → `core.api_verb_route` red.
- **FR-011**: A call number MUST NOT be used twice while any file still names it, damaged lines included.
- **FR-012**: A song batch MUST refuse to start on a cap that is not an amount above 0, or on a plan without the cap that the approval
  names (`factory.cap_unreadable`). Plant F1.
- **FR-013**: An attempt folder without a readable record MUST count at the planned worst case (Plant F2) and MUST stop the next start
  (`factory.record_unreadable`, Plant F3) until the person approves the plan again. The approval lists each lost record and covers only
  these.
- **FR-014**: A rerun MUST be refused when it is not known whether a safety check stopped the song (`factory.safety_stop_unknown`).
  No approval lifts this. Plant F4.
- **FR-015**: A release MUST count only when it names who released the batch and when (`factory.release_unreadable`). Plant F5.
- **FR-016**: The list of things that need a person MUST name a lost record and an unreadable release.
- **FR-017**: Files that can be read MUST be handled and written as today, byte for byte.

### Key Entities

- **Guarded file**: a file whose loss would lift a limit, a consent or an approval.
- **Decision**: one line in `<file>.decisions.jsonl` beside the guarded file: what was decided, about which file, why and when.
- **Kept file**: `<file>.unreadable-N`, the unreadable file under another name.

## Owner texts (each waits for the owner's yes)

- W1: "Claude Code stays off: its settings file <path> is missing, although earlier records show that it was there. Put it back if you
  have a copy. To start with new settings, press Start with new settings in AI settings > Claude Code: your call cap is then gone and the
  call count starts at 0." The last sentence also replaces the one about renaming the file in MG-4793 (T3).
- W2, buttons: "Start with new settings", then "Yes, start with new settings".
- W3, after the first press: "Your call cap and the consents are then gone and the call count starts at 0. A file that can't be read is
  kept under another name. Press the button again to do it."
- W4: "New Claude Code settings saved. Claude Code is off; turn it on above to use it."
- W5: "Claude Code's settings can be read again and are shown now. Nothing was changed."
- W6: "The Claude API is not used: its cost record <path> <can't be read (reason) | is missing, although earlier records show that it was
  there>, so it is not known how much of the cost limit is left. Nothing was sent. Put the file back if you have a copy, or start a new
  cost record: the earlier calls that are still known, <amount> USD, then count against the limit." The question under it: "Start a new
  cost record?", title "Cost record of the Claude API".
- W7: "the list of this song's Claude API calls <path> can't be read (<reason>), so <call> may have been answered or resent already.
  Nothing was sent. Put back a copy of the file, or prepare the change again as a new request".
- W8, batch, cap: "the cost cap in the plan <path> can't be read (it says <value>). Put back a copy of the file, or set the cap again with
  `factory plan` and --cap-usd-eq N --cell-worst-usd-eq N, then approve the plan again; nothing was sent"; without a cap: "the plan <path>
  holds no cost cap, although the approval beside it names one", then the same ways out.
- W9, batch, record: "cell <n>: the record <path> <…>, so its cost, a limit it met or a safety stop is not known. Put back a copy of the
  file, or check the account and approve the plan again with `factory consent --run DIR --plan-sha256 SHA` to go on without it: a cost
  that can't be read then counts at the planned worst case; nothing was sent".
- W10, batch, rerun: "cell <n>: <path> is missing or can't be read, so it is not known whether Claude's safety check stopped this song. It
  is not sent again. Put back a copy of the file, write the brief differently in a new plan, or leave the song out; nothing was sent".
- W11, batch, release: "the pilot's release <path> <…>, so the rest of the batch is not released. Read the pilot songs and release it again
  with `factory release --run DIR --author NAME`; the old file is kept under another name; nothing was sent".
- Reasons: "it can't be opened", "it is not a file", "it is too large", "it is damaged", "it is damaged: 1 amount can't be read", "a newer
  version of MidiGenesis wrote it", and for a release "it does not say who released the batch", "it does not say when the batch was
  released".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every case of the tests in which a guarded file is unreadable or gone, 0 calls are sent and 0 bytes of the file change.
- **SC-002**: With 3.40 USD booked and one damaged line, the room under a 5.00 USD limit is 1.60 USD or less, also for a second program.
- **SC-003**: Each of the 12 plants turns its named test red.
- **SC-004**: In 100% of the refusals the person reads the file's path and at least one way out.
- **SC-005**: The existing tests of the batch, the cost record and the Claude API route pass unchanged; of the Claude Code tests only
  the one about renaming the file changes.

## Assumptions

- No provider is contacted and no key or song text is shown or recorded. A decision holds a file name, a reason and amounts only.
- Nothing is resent by itself, and no other AI takes over (MG-4793 FR-008 holds for a file that is gone too).
- The approval of a changed model (`model-resolved.json`) is MG-4852. The person's own model limits, the key ring, the proof budget, the
  song budget and the quiet time of the experiment runner are MG-4874. Both use the reader of this feature.
- Two programs that can both read the settings file and overwrite each other's copy: MG-4321.
- When the cost record and every list of calls are gone together, nothing shows an earlier use, and it counts as a first start.
