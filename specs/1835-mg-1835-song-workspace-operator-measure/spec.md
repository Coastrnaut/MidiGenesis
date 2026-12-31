# Feature Specification: Report the confirmed save time while an audition plays

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1835 (ledger AC-1, CAP-0330, owner-start): "measure confirmed save time during audition: confirmed save
time reported. Test backlog.cap_0330.ac01_measure_confirmed_save_time_during_a [fail: planted: save-status where the
measure confirmed save time during audition step is skipped, so 'confirmed save time reported' does not hold]".
Nearest MG-549 (the ledger's pointer; the closer neighbours on main are MG-337 save status, MG-342 autosave, MG-547
asynchronous store and MG-545 interaction latency).

On main: the save status knows whether a change is pending, saving, saved or failed, and which version was saved, but
not when the save was confirmed or how long it took; playback (audition) and saving are independent, but nothing proves
that a save made while an audition plays is confirmed and timed.

Smallest testable reading (stated because the ledger text is short): while an audition plays, each confirmed save
reports (a) the time the save was confirmed and (b) the time from the oldest edit in that save to its confirmation, both
on the caller's clock; the audition keeps playing unchanged. A save that is not confirmed (failed, refused, still
saving) reports no confirmed time. Song kinds: workspace songs (the autosaved kind); a classic `.mgproj` has no save
status and is not covered.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: When a later edit is still pending after a confirmed save, does the status keep the confirmed time? → A: Yes: the
  confirmed time names the last confirmed save even while the state is pending again; it is replaced only by the next
  confirmed save.
- Q: Which edit time starts the delay when edits keep coming during a slow store? → A: The completion time of the
  oldest edit in the stored batch; edits completed after the store started belong to the next save.
- Q: What does "during audition" require of the test? → A: The audition (song or candidate playback) is playing for the
  whole sequence; the same check also runs once with nothing playing and gives the same times.

### Session 2026-12-31 (the lead's ruling 583; the two sentences wait for the owner's yes)

- Q: Where does a person see the time? → A: In the tooltip and in the screen-reader description of the save label at the
  bottom of the window: "Last saved at {time}.", or "Nothing has been saved since this song was opened." The label's own
  text stays as it is (FR-006).
- Q: Which time? → A: The moment at which the save was confirmed, as date and time of day of this computer. The delay
  isn't shown: a musician can't use it.
- Q: What do Undo, Redo, an accepted result, a restored version or a merge count as? → A: As saves: each stores a new
  version of the song. Their time is the time that the stored version carries.
- Q: What happens after a switch of branch? → A: The time is that of the branch now in front (ruling 584). When this window stored nothing
  on it, but did on another branch, neither sentence is shown. An earlier answer here said that the time stays; it gave way to the ruling.
- Q: Do the versions of an album run count? → A: Yes. The album loop stores them on a thread and a connection of its own, but it is this
  window that stores them. They count for the branches of the run, not for the branch in front.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Saves made during an audition report their confirmed time (Priority: P1)

A musician edits a song while an audition plays. The save status shows when the latest edit was confirmed saved and how
long that took, so the musician knows the work is safe without stopping playback.

**Why this priority**: the acceptance item.

**Independent Test**: on a simulated clock, start an audition, complete an edit, let the autosave store it; the save
status reports the confirmation time and the delay; the audition is still playing at the same position.

**Acceptance Scenarios**:

1. **Given** an audition playing and one edit completed at t=1000 ms, **When** the autosave confirms it at t=1500 ms,
   **Then** the save status reports confirmed at 1500 ms and a delay of 500 ms.
2. **Given** three edits at 1000, 1200 and 1400 ms stored together at 1900 ms, **When** confirmed, **Then** the delay is
   900 ms (from the oldest edit in the save).
3. **Given** the saves above, **When** the audition is read afterwards, **Then** it is still playing, at the same
   position, with no new playback event.

---

### User Story 2 - No confirmed time without a confirmed save (Priority: P1)

A failed or refused save, or one still in progress, never shows a confirmed time for that save, so the status never
implies safety that was not reached.

**Why this priority**: an honest status is the point of the report.

**Independent Test**: a storage failure, a refusal and an in-flight store each leave the confirmed time of the previous
confirmed save (or none) and never a new one.

**Acceptance Scenarios**:

1. **Given** a save that fails, **When** the status is read, **Then** the confirmed time is the previous one (or none)
   and the state is failed.
2. **Given** a save handed to the writer thread and not yet answered, **When** read, **Then** no new confirmed time.
3. **Given** a save the workspace refuses (for example a locked track), **When** read, **Then** no new confirmed
   time and the state returns to the stored head's status.
4. **Given** a save confirmed through the lost-acknowledgement read-back, **When** read, **Then** the confirmed time is
   the read-back time and the status says it came from the read-back.

---

### User Story 3 - The person reads when the song was last saved (Priority: P1)

A musician rests the pointer on the save label, or a screen reader reads its description, and learns when the song was
last saved. After a failed save it is still the time of the last good one.

**Why this priority**: without it nobody sees what the program knows.

**Independent Test**: through the window, with a clock that the test sets: the tooltip and the description after the
opening, after a save by itself while the song plays, after a failed save and after its retry.

**Acceptance Scenarios**:

1. **Given** a song that was just opened, also one saved in an earlier session, **When** the person reads the save label's
   tooltip, **Then** it says "Nothing has been saved since this song was opened."
2. **Given** an edit and the song playing, **When** the edit is saved by itself, **Then** the tooltip and the description
   say "Last saved at {time}." with the local time of that save, the label's text is as before, and the song plays on.
3. **Given** a good save at one time and a failed one later, **When** the tooltip is read, **Then** it names the first
   time; after a successful retry it names the time of the retry.
4. **Given** Undo stores a version, **When** the tooltip is read, **Then** it names the undo's time.
5. **Given** a classic song without a song folder, **When** the tooltip is read, **Then** it holds neither sentence.
6. **Given** two branches that this window saved at two times, **When** the person switches, **Then** the tooltip names the
   time of the branch now in front. A branch on which this window stored nothing, while it did on another one, gets neither
   sentence, because neither would be true.
7. **Given** a song in which nothing was saved since the opening, **When** an album run from the Roles views has ended, **Then** the
   tooltip no longer says that nothing was saved, and each branch of the run on which it stored a version has the time of its newest one.
8. **Given** an edit that waits, **When** another program stores a version and the edit is refused, **Then** that version's
   time isn't shown as a save, and the window still says what became of the edit.

### Edge Cases

- A song opened without any save yet: no confirmed time.
- The synchronous and the writer-thread store paths both report the time, and so does an uncertain save later
  confirmed by a stale refusal (the stored head holds exactly the pending music).
- No clock supplied: no time is reported and every existing behaviour is unchanged (old route).
- The time is in memory only; nothing new is stored in the song, so stored songs replay unchanged.
- The badge text stays as it is (CHART and existing readers unaffected); the time is an extra field.
- No provider, network or audio device is used; the audition is the playback state only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each confirmed save MUST report its confirmation time and the delay from the oldest edit it stored, on
  the caller's clock.
- **FR-002**: Saves confirmed while an audition plays MUST report the same, and the audition's state, position and
  event list MUST be unchanged by saving.
- **FR-003**: A failed, refused or in-flight save MUST NOT report a new confirmed time.
- **FR-004**: A save confirmed by the lost-acknowledgement read-back MUST report the read-back time and mark its
  source.
- **FR-005**: Without a clock the save status MUST behave exactly as before (no time fields).
- **FR-006**: The report MUST be in memory only and MUST NOT change the stored song or the badge text.
- **FR-007**: The confirmed time MUST stay until the next confirmed save, also while newer edits are pending.

- **FR-008**: The tooltip and the screen-reader description of the save label MUST say "Last saved at {time}." with the
  date and time of day, in local time, at which this window last stored a version on the branch shown since the opening of the
  song (ruling 584), or "Nothing has been saved since this song was opened." when it stored none on any branch.
- **FR-009**: The time shown MUST NOT move with a save that failed, was refused or is still running.
- **FR-010**: Each version that this window stores in the song MUST count as a save, also those that do not pass the
  automatic save (Undo, Redo, an accepted result, a restore, a merge, the versions of an album run). It counts for the branch it is
  stored on.
- **FR-011**: A version that another program stored MUST NOT count as a save of this window.

### Key Entities

- **Save status**: state, saved version, failures, commits, and now the confirmed time and delay.
- **Audition**: the playback state (owner, position, playing), read only here.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 confirmed-save scenarios report the exact times (1500/500 and 1900/900 ms) on the simulated clock.
- **SC-002**: The audition's position and event count are identical before and after the saves.
- **SC-003**: 3 of 3 unconfirmed cases report no new confirmed time; the read-back case reports its time and source.
- **SC-004**: The existing save-status and autosave checks pass unchanged.

- **SC-005**: 8 of 8 scenarios of User Story 3 hold in the real window, checked on the words that the person sees.

## Assumptions

- The clock is simulated in tests (no real waiting), as in the existing autosave checks.
- The studio window passes its clock, so the save status of an open song holds the time; the window shows it (User Story 3).
- "Measure" means the reported delay per save; no aggregate statistic is required.
