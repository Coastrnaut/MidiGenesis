# Feature Specification: Automatic revision starts from the song, not from a new one

**Feature Branch**: `fix/mg-4158-4159-lost-edits` (spec folder `specs/4158-mg-4158-auto-revise-starts-from-the-song`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4158 (extends MG-1544; the product entry point is MG-2720, the loop is MG-682). Found by research
(RP-397, RP-399, RP-679, 2026-12-22, page `docs/lab/research-review-audit/rp397-rp399-rp679-edits-and-diff.md` on
research/paper, evidence in `MidiGenesis-tmp/research-r/runs-8`). `studio auto revise` builds a new song from the plan
at seed 1 and revises that one, not the song on main. So a hand edit is gone from the draft without a word (28 of 28
songs), and the merge preview then offers the old note as a change, so merging the draft would undo the edit. A song
made at seed 2 comes back as the seed 1 song (21 of 21). A song with a region lock anywhere is refused (the new song
has no locks, so the draft would remove them), even when the lock is on another part.

## Clarifications

### Session 2026-12-22

Resolved with documented defaults (autonomous run; lead decisions, reversible):

- Q: What does resample take from each newly made song, now that it starts from the song on main? → A: The whole located part (all its bars); every other part, lock and setting stays the starting version's. Taking only the located bars would make it the same as located repair, and taking the whole song would lose the edits again.
- Q: Which plan state does the draft get? → A: The starting version's: a plan that main holds as attached stays attached; a plan that a hand edit detached stays detached, with the same reason, so the draft never claims that the plan describes edited music.
- Q: How is "the plan main holds" compared with the `--plan` file? → A: In canonical form (the parsed plan written out the same way), so layout and comments of the file do not matter; any musical difference refuses.
- Q: What happens when main moves between reading it and creating the draft? → A: The draft is created from the version that was read (by its revision), never from main's newer head; the output's `start_revision` names it.
- Q: Is a round that changes a locked note of the located part refused, or is the whole run refused? → A: The round is refused with the reason `locked` and the loop goes on; the run is refused before any work only for the cases of FR-005.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hand edit stays in the revision draft (Priority: P1)

A person makes a song from a plan, changes one note of the bass by hand on main, and then asks `studio auto revise` to
bring the lead's highest note in bars 1-4 under a bound. The draft `auto/revise-N` has the person's bass note as they
left it; only the lead's notes in bars 1-4 may differ from main.

**Why this priority**: today the edit is lost silently, and a later merge of the draft would remove it from main too.

**Independent Test**: through the real `midigenesis_ws` program: import a plan, change one note of another part with
`studio edit apply`, run `studio auto revise --arm located-repair`, export the draft: the changed note is there with its
new pitch, and every note outside the lead's bars equals main's.

**Acceptance Scenarios**:

1. **Given** a song made from a plan and one note of part B changed by hand on main, **When** the person runs auto revise
   for part A with located repair, **Then** the draft holds the changed note of part B with its new pitch, and every
   note outside part A's located bars is the same as on main (same number, start, length, pitch, loudness).
2. **Given** the same, **When** the person runs auto revise for part A with resample, **Then** the same holds: the
   changed note of part B is in the draft, and only part A's notes may differ.
3. **Given** the same, **When** the draft is previewed for a merge into main, **Then** the changed note of part B is not
   listed as a change to take.

---

### User Story 2 - A song made at another seed stays that song (Priority: P1)

A person imports a plan at seed 2 and runs auto revise. The draft is the seed 2 song with only the located part changed;
the distance before the first round is measured on the seed 2 song.

**Why this priority**: today the draft is the seed 1 song, so everything the person chose by picking seed 2 is replaced.

**Independent Test**: import at seed 2, run auto revise with one round: every note outside the located bars equals the
seed 2 song, and at least one of them differs from the seed 1 song (the seed matters for this plan).

**Acceptance Scenarios**:

1. **Given** a song imported at seed 2, **When** the person runs auto revise, **Then** the record's initial distance is
   the distance of the seed 2 song, and the draft's notes outside the located bars are the seed 2 song's.
2. **Given** a song whose constraint is already met, **When** no round improves it, **Then** the draft's notes equal
   main's notes.

---

### User Story 3 - A lock on another part does not block the revision (Priority: P2)

A person puts a region lock on the drums in bars 5-8 and runs auto revise for the lead in bars 1-4. The revision runs,
the draft keeps the lock, and the locked drum notes are unchanged. A lock on the located part in the located bars still
keeps those notes: no round may change them.

**Why this priority**: today every song with any region lock is refused, with a message about permission to unlock.

**Independent Test**: `studio lock add` a region lock on another part, run auto revise, export the draft: the lock is
there, the locked notes are unchanged, the command ends with success.

**Acceptance Scenarios**:

1. **Given** a region lock on part B, **When** the person runs auto revise for part A, **Then** it ends with success, the
   draft has the same lock, and every locked note of part B is unchanged.
2. **Given** a region lock on part A over the located bars, **When** the person runs auto revise for part A, **Then** no
   round that changes a locked note is accepted (each such round is refused with the reason `locked`), and the draft's
   locked notes equal main's.
3. **Given** the song's stored settings (for example the pad and bass guard of MG-1544), **When** auto revise runs,
   **Then** the draft keeps them (MG-4040 saw the setting lost).

---

### User Story 4 - A song that does not fit the plan is refused before any work (Priority: P2)

When the song on main cannot be revised from the given plan, the command says why and writes nothing.

**Why this priority**: a revision that starts from a song the plan does not describe would either fail later or
silently start from something else.

**Independent Test**: each case through the real program ends with exit 5 and a named reason; no `auto/revise-` branch
exists afterwards and main is unchanged.

**Acceptance Scenarios**:

1. **Given** a song on main with no plan (a classic song or an imported MIDI file), **When** the person runs auto
   revise, **Then** it is refused with a reason saying the song has no plan.
2. **Given** a song made from plan P and a different plan Q given with `--plan`, **When** the person runs auto revise,
   **Then** it is refused with a reason saying the plan is not the song's plan.
3. **Given** a constraint naming a part the song does not have, or a song whose tempo or metre no longer agrees with the
   plan, **When** the person runs auto revise, **Then** it is refused with that reason.
4. **Given** resample on a song whose other parts were edited, **When** the person runs it, **Then** it runs and keeps
   those edits (User Story 1, scenario 2); it is not refused for them.

### Edge Cases

- The located part was deleted by hand on main: refused before any work (the part is missing).
- A hand edit inside the located bars of the located part: located repair may replace it (that is what the person asked
  for); the draft names the revised bars in the record as today.
- Main moved between reading it and writing the draft: the draft is built from the version that was read and starts
  from that version, so nothing on main can be reverted by the draft.
- A plan changed with `mgl patch` on main: the plan given must be the plan main now holds.
- Settings and every other stored song data outside the located part are carried, not dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Automatic revision MUST start from the current version of the song on main (its notes, note numbers,
  locks, stored settings and intent constraints), not from a song newly made from the plan.
- **FR-002**: The draft MUST differ from the starting version only in the located part: for located repair only in the
  located bars of that part, for resample only in that part.
- **FR-003**: The distance before the first round MUST be measured on the starting version, and the record's initial
  distance MUST be that value.
- **FR-004**: A round whose candidate would change locked music of the starting version MUST be refused with the reason
  `locked` and never accepted; region locks, locked notes, locked parts and locked sections of other parts MUST NOT
  refuse the run.
- **FR-005**: Before any round and any write, the run MUST be refused with exit 5 and a named reason when: the song on
  main has no plan; the given plan is not the plan main holds; the located part is missing from the song or the plan;
  the plan's tempo, metre or resolution no longer agree with the song. Nothing is written in these cases.
- **FR-006**: There MUST be one behaviour and no option for the old start (AC-5). The loop's core form takes the
  starting song as an input; the MG-682 test gives it the song made from the plan at seed 1 as its input, which is not a
  product option.
- **FR-007**: The command's output MUST name the version it started from (`start_revision`), so the person can see what
  the draft is based on.
- **FR-008**: The draft branch MUST start at that same version, even when main moved meanwhile.
- **FR-009**: The draft MUST keep the starting version's plan state: attached stays attached, detached stays detached with the same reason.

### Key Entities

- **Starting version**: the version of the song on main when the command runs: notes with their numbers, locks, stored
  settings, and the plan held with it.
- **Located part**: the part, bars and bound of the constraint file.
- **Draft**: the branch `auto/revise-N` with one version, the best candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the test song, a note changed by hand on another part is in the draft with its new value for both arms
  (2 of 2), and 0 notes outside the located part differ from main.
- **SC-002**: A song imported at seed 2 keeps every note outside the located bars of the seed 2 song (0 differ), while
  at least one of those notes differs from the seed 1 song.
- **SC-003**: With a region lock on another part the run ends with success (exit 0) and 0 locked notes change; with a
  lock on the located bars 0 accepted rounds change a locked note.
- **SC-004**: Each of the 4 refusal cases of User Story 4 ends with exit 5, a named reason, no new branch and main
  unchanged.
- **SC-005**: Each acceptance test fails on today's start (the planted fault: the loop starts from the plan's seed 1
  song), so the tests are shown to detect the fault.
- **SC-006**: The MG-682 test (`core.r6_revision_arms`) and the MG-2720 tests (`backlog.r8_447.ac01`, `.ac02`) still pass.

## Assumptions

- The given `--plan` stays required, as today; it must be the plan main holds (compared in its canonical form, so a
  re-formatted file of the same plan matches). Using main's own plan when `--plan` is left out is not part of this
  feature.
- "Resample" keeps its rounds and seeds (seed base plus round number) but takes only the whole located part from each
  newly made song; the rest of the song is the starting version (Clarifications). Research confirmed no recorded study
  needs the old start (AC-5).
- The MG-682 record format is unchanged; `start_revision` is a new field of the command output only.
- User's way: the command line (`midigenesis_ws studio auto revise`); the studio window has no auto revise action, and
  MCP reaches the same command code.
