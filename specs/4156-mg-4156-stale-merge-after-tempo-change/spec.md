# Feature Specification: A proposal can still be merged after an earlier tempo change (MG-4156)

**Feature Branch**: `fix/draft-merge-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Research RP-220, RP-543 and RP-213. The person accepts a proposal that was made on an older version of the song
with `studio proposals accept ID --base REVISION --merge-stale`. When the song's tempo changed since that version, anywhere
before the proposal's last bar, the proposal is refused as "made around material that changed" (meter), in 24 of 24 songs,
although notes are kept in ticks and a tempo change moves none of them. `studio proposals check` says the same.
Predecessor MG-2169 (whole-song proposals merged onto a newer version when nothing around them changed).

## Clarifications

### Session 2026-12-22

- Q: Does a tempo change inside the bars the proposal changed still refuse it, as the MG-2169 test expects today? → A: No. A tempo change moves no note anywhere, so it is never a reason to refuse; the MG-2169 test line that expects a refusal for a tempo change inside the proposal's bars is changed to expect the merge.
- Q: How does `studio proposals check` show a proposal whose tempo clashes with the song's? → A: As state `conflict` with code `ws.merge.conflicts`, the same way it shows a note both versions changed; not as `stale`.
- Q: How are the two tempos written in the conflict message? → A: In beats per minute at the start of the song, with the fewest decimals, up to 6, that give the stored tempo again when typed in, and with every later change and its place, for example "the song 100 bpm, the proposal 90 bpm with 80 bpm from bar 9". Of a version with more than 8 later changes the first 8 are written and the rest counted, and the first place where the two versions differ is named, so two different tempos never read the same.
- Q: Does the way the message names to the proposal's tempo always work? → A: Yes. The person accepts the proposal on the newest version (no tempo check runs there, and the song keeps its tempo) and then changes the song's tempo. Setting the tempo first and accepting again is not named: with later changes the start tempo alone was refused once more (reader II, 2026-12-23).

### Session 2026-12-23

- Q: Which tempos must the fewest-decimals rule give back exactly (independent reader aa4d)? → A: Tempos of 8 bpm or
  more; a slower tempo is written with 6 decimals and its first differing place is named.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tempo change of the song does not make a proposal stale (Priority: P1)

The person asked a role for a new bass line, then slowed the song down from 120 to 100 beats per minute. They accept the
bass proposal with `--merge-stale`. The bass comes into the song and the song keeps its new tempo.

**Why this priority**: today every proposal made before a tempo change is refused, so the paid work of the role is lost
whenever the person changes the tempo, which is one of the most common edits.

**Independent Test**: a song, a proposal on it, a tempo change on main, then accept with `--merge-stale`. The accept
stores one version, the proposal's notes are in it and the tempo is the new one. The same with the earlier rule planted
back is refused (today's refusal).

**Acceptance Scenarios**:

1. **Given** a proposal made on version A and a tempo change on main after A (at the first bar, inside the proposal's
   bars, or after them), **When** the person accepts it with `--merge-stale --base A`, **Then** it is merged, the result
   says the check passed, and the stored song has main's new tempo and the proposal's notes.
2. **Given** the same situation, **When** the person runs `studio proposals check`, **Then** the proposal is listed as
   fitting, not stale.

---

### User Story 2 - A proposal that changes the tempo itself asks which tempo counts (Priority: P2)

The proposal set its own tempo, and the person also changed the tempo on main to a different value. Accepting it with
`--merge-stale` does not pick one of them silently: it stops and asks the person which tempo counts.

**Why this priority**: today the merge would keep the song's tempo and only list the proposal's as left out, which the
person may not read.

**Independent Test**: a proposal with tempo 90 made on a song at 120; main changes to 100; accept with `--merge-stale` is
refused with a conflict that names both tempos, nothing is stored, and the proposal stays open.

**Acceptance Scenarios**:

1. **Given** the proposal and main both changed the tempo to different values, **When** the person accepts with
   `--merge-stale`, **Then** the accept is refused as a conflict (exit 7), the message names the tempo of the song and
   the tempo of the proposal and says what the person can do (accept on the newest version to keep the song's tempo; accept there and then change the song's tempo to the proposal's to take that one). The merge window has no tempo choice, so the message does not name it. Nothing is stored, and the refusal is recorded once.
2. **Given** the proposal and main changed the tempo to the same value, **When** the person accepts, **Then** there is
   nothing to choose and the proposal is merged.
3. **Given** only the proposal changed the tempo, **When** the person accepts, **Then** the merge takes the proposal's
   tempo as MG-3563 does today.
4. **Given** the proposal starts at 90 and goes to 80 later in the song, and main changed to 100, **When** the accept is
   refused and the person does what the message says to take the proposal's tempo, **Then** nothing is refused again, and
   the song has the proposal's notes and its whole tempo.
5. **Given** two versions with the same start tempo and the same number of later changes at other places or of other
   values, **When** the accept is refused, **Then** the two tempos in the message read differently.

---

### User Story 3 - A change of metre is still judged by its own rule (Priority: P2)

A change of time signature moves bar lines, so a proposal made around the old bars can fit badly. That stays a reason
to refuse, and is named as a metre change.

**Independent Test**: main changes bar 2 to 3/4 after the proposal was made; accept with `--merge-stale` is refused with
`ws.proposal.context_stale` naming "meter", as today.

**Acceptance Scenarios**:

1. **Given** a metre change on main inside or before the proposal's bars, **When** the person accepts with
   `--merge-stale`, **Then** it is refused with `ws.proposal.context_stale` and the message names the metre change and
   its bars.
2. **Given** a tempo change and a metre change together, **When** the person accepts, **Then** it is refused for the
   metre, and the message does not blame the tempo.

---

### User Story 4 - Accepting against the newest version says that the clash check was skipped (Priority: P3)

The person was told that the proposal's base is not the head, and accepted again with the newest version id (no
`--merge-stale`). The proposal is merged as before, but the answer now says that the check for changes around the
proposal and for clashes was not run, and how to run it.

**Independent Test**: a proposal made on A; main moves to B (a chord change under the proposal); accept with `--base B`
and no option: it is merged as today, and the answer carries `stale_check.status = "skipped"` with the proposal's base and
the head, and a note naming `--merge-stale --base A --dry-run`.

**Acceptance Scenarios**:

1. **Given** the head moved since the proposal was made, **When** the person accepts with the head's id and without
   `--merge-stale`, **Then** the answer says `stale_check.status` "skipped", names both versions and how to run the check.
2. **Given** the head did not move since the proposal was made, **When** the person accepts with the head's id, **Then**
   no stale check is reported, as today.

### Edge Cases

- A tempo change after the proposal's last bar: never a reason to refuse (it is not today either).
- A tempo change inside the bars the proposal changed: not a reason to refuse either (Clarifications); MG-2169's test
  of that case changes from a refusal to a merge.
- A tempo change that only changes whether a tempo was declared: treated as a tempo change, never as a reason to refuse.
- A proposal made on the version the head still is: nothing changes; no check runs (status "not_needed" with
  `--merge-stale`, nothing without it).
- A dry run (`--dry-run`) reports the same as the real accept and stores nothing, refusals included (not recorded).
- The proposal and main changed the tempo to the same value: nothing to choose (Story 2, scenario 2); also when only one of
  them declares it.
- A proposal that only declares the tempo it was made on has not changed the tempo: nothing to choose, the song keeps its
  tempo.
- The rule for scoped proposals (MG-1238 acceptance with context, where the proposal names what it read) is not changed
  by this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check of a whole-song proposal made on an older version MUST NOT count a tempo change of the song since
  that version as a change around the proposal; the metre, key, chords, form and the notes it was made around are judged
  as before.
- **FR-002**: When such a proposal passes the check, the merged song MUST keep the song's current tempo, unless only the
  proposal changed the tempo, in which case it takes the proposal's tempo (MG-3563 rule).
- **FR-003**: When the proposal and the song both changed the tempo, to different values, the accept with
  `--merge-stale` MUST be refused as a conflict (`ws.merge.conflicts`, exit 7) whose message names both tempos in beats
  per minute, each with the fewest decimals, up to 6, that give the stored tempo again when typed in (for tempos of 8 bpm or more; a slower tempo is written with 6 decimals and its first differing place is named): at the start of the
  song and at every later change with its bar (beat and tick when it is not on the bar line), in the song's bars. More than
  8 later changes are counted after the eighth, and the first place where the two versions differ is named. The message
  says what the person can do (accept on the newest version to keep the song's tempo; accept there and then change the song's tempo to the proposal's to take that one); the merge window has no tempo choice, so the message does not name it. Each way it names MUST work without a second refusal; nothing is stored and the refusal is recorded as other refusals are.
- **FR-004**: A change of metre MUST still refuse the proposal with `ws.proposal.context_stale`, naming the metre and its
  bars; a tempo change alongside it MUST NOT be named as the reason.
- **FR-005**: `studio proposals check` MUST give the same verdict as the accept with `--merge-stale` for each proposal
  (fits, stale or conflict); a tempo clash of FR-003 is listed as state `conflict` with code `ws.merge.conflicts`.
- **FR-006**: Accepting a proposal against the current head without `--merge-stale`, when the head moved since the
  proposal was made, MUST report `stale_check` with status `skipped`, the proposal's base, the head, and a note saying the
  check of changes around the proposal and clashes runs with `--merge-stale --base <proposal base>`; the accept itself
  behaves as before.

### Key Entities

- **Proposal**: a staged whole-song candidate with the version it was made on (its base) and its content.
- **Stale check**: the answer to "does an older proposal still fit the song": status `passed`, `not_needed` or
  `skipped`, the proposal's base and the head.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted song with a tempo change on main at the first bar, inside the proposal's bars and after them,
  3 of 3 proposals are merged with `--merge-stale` and keep the new tempo; with today's rule planted back, the first two
  are refused (the planted fault is caught).
- **SC-002**: A proposal and a song that both changed the tempo differently are refused 1 of 1 times with a message
  naming both tempos, and 0 versions are stored. Both ways the message names are followed to the end with 0 further
  refusals, also for a tempo that changes later in the song, and 0 pairs of different tempos of 8 bpm or more read the same.
- **SC-003**: A metre change is refused 1 of 1 times, naming the metre, with or without a tempo change beside it.
- **SC-004**: The proposals check and the accept give the same verdict for every planted case.
- **SC-005**: An accept against the newest version after the head moved reports "skipped" 1 of 1 times; an accept
  against an unmoved head reports no check.

## Assumptions

- AC-4's "says when the clash check was skipped" is chosen over "does the check": running the check on every accept would
  refuse accepts that MG-2169 allows by design ("a person who reviewed the newest version accepts it as before"). The
  answer now says so instead. Other ways to promote (MCP `song.promote`, the studio window) are not proposal accepts and
  keep their behaviour; the merge action itself is not changed (agreed with the agent working on it, MG-4159).
- "Asks which one counts" (AC-2) on the command line means a refusal that names both tempos and names the two ways to
  choose; the command never prompts.
- Tempo is compared as the full list of tempo changes and whether a tempo was declared, as MG-3563 compares it. For the
  question of FR-003 only the list counts, since the declaration changes nothing a person can hear or choose.
- No MGL schema or grammar change; `theory::instrumentForTrack` and frozen hashes are untouched.
