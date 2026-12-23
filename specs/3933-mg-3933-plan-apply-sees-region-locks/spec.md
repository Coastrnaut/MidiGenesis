# Feature Specification: Plans and workbench proposals respect locked bars

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3933: "Applying a plan and the composer workbench see region locks and the notes of locked sections."

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Does the plan editor also check the locks while the person types? → A: No. The song is made only for a preview and for
  Apply. The check while typing stays as fast as it is, and Apply refuses by itself.
- Q: With which seed does the preview make the song? → A: With the seed that is chosen in the panel, the one Apply will use.
- Q: A region lock may protect only pitch and loudness, so that notes may move. What does the comparison do with a phrase
  made anew there? → A: It is refused. Its notes are new ones, and the lock refuses added and removed notes.
- Q: Does a refused preview still show the outline of the plan? → A: Yes, as for the refusals of today, with the reason in the
  list of problems.

## User Scenarios & Testing *(mandatory)*

A musician can lock a whole track, single notes, single chords, a section, or a **region**: a range of bars on some or all
tracks. A **plan** is a text that describes a whole song. Applying it makes the song anew. The studio has two places for
this: the plan editor and the composer workbench. The workbench also offers **proposals**, small changes to the song that
the musician compares and then approves.

Both places first ask whether the song has locks. That question overlooks region locks. A song whose only lock is a region
is therefore made anew as if nothing were locked, and the lock itself disappears. The workbench also remembers only that a
section is locked, not the notes in it. A proposal that changes these notes passes the comparison as safe. The refusal comes
late, when the song is saved, or not at all. A **classic song** (one project file) and a **song folder** (every version
kept) both have this problem.

### User Story 1 - A plan leaves my locked bars alone (Priority: P1)

As a musician I lock bars 5 to 8 of one track and then apply a plan. If the plan has other notes there, I am told before I
apply it which lock stands in the way. If it leaves those bars alone, it is applied and my lock is still there.

**Why this priority**: today the locked bars and the lock are lost.

**Independent Test**: a song whose only lock is a region lock on bars 5 to 8 of one track; preview and apply two plans.

**Acceptance Scenarios**:

1. **Given** that song in the plan editor, **When** I preview a plan with other notes in those bars, **Then** the preview is
   refused with the name, the bars and the reason of the lock, Apply is off, and the song is unchanged.
2. **Given** that song in the plan editor, **When** I preview and apply a plan that changes only another track, **Then** it is
   applied, the four bars have the same notes, and the region lock is unchanged.
3. **Given** that song in the workbench, **When** I load the first plan, **Then** it is refused with the same words and the
   song is unchanged; **When** I load the second, **Then** it is loaded and the four bars and the lock are unchanged.
4. **Given** a song folder in place of a classic song, **When** I do the same, **Then** the answers are the same, and a refused
   plan stores no version.

---

### User Story 2 - A proposal that reaches locked bars is refused at the comparison (Priority: P1)

As a musician I compare a proposal. If it changes notes in a locked section or region, the comparison says so and names the
lock, and I cannot approve it.

**Why this priority**: the comparison is where the musician decides; it must not call a change safe that is not.

**Independent Test**: proposals that change loudness, transpose or make a phrase anew, over a song with a locked section or
region.

**Acceptance Scenarios**:

1. **Given** a song with a region lock on two bars of a track, **When** I compare a proposal that changes the loudness of that
   track, transposes it or makes its phrase in these bars anew, **Then** the comparison is refused naming the lock, and Approve
   stays off.
2. **Given** a song with a locked section, **When** I compare the same proposals for a track that plays in it, **Then** each is
   refused naming the section.
3. **Given** either song, **When** I compare a proposal that changes nothing in locked bars, **Then** I can approve it and the
   song becomes what the comparison showed.
4. **Given** either song, **When** the workbench offers its own proposals, **Then** none of them changes locked bars.

---

### User Story 3 - Songs without such locks behave as before (Priority: P2)

As a musician whose song has no locks, or only locked tracks, notes or chords, I notice nothing.

**Why this priority**: applying a plan must give the same music as before.

**Independent Test**: compare the song made from a plan with the one made before this change.

**Acceptance Scenarios**:

1. **Given** a song without locks, **When** I apply a plan, **Then** the new song is the same, byte for byte, as before this
   change.
2. **Given** a song with only a locked track, note or chord, **When** I apply a plan, **Then** the music is the same as before
   this change.

---

### Edge Cases

- The stored region locks cannot be read: the song counts as locked, and no plan or proposal that changes it goes through.
- A region lock on bars after the end of the new song: the locked notes would be lost, so the plan is refused.
- A region lock that protects only the timing or only the pitches and loudness of its notes: what the lock allows stays
  allowed at the comparison.
- A track lock and a region lock on the same track: each is checked; the refusal names each lock that is touched.
- The preview was accepted and then the seed is changed: Apply checks the song it is about to make, not the previewed one.
- Two locked sections of one name: the refusal says the bars.
- Locking or unlocking bars in a song folder changes no music: the song keeps its plan, and the workbench still offers
  proposals (MG-328 says this for every lock; a region lock was missed). This fault is on main today: there, locking bars
  detaches the plan, and the workbench refuses with "the plan is detached".
- After any refusal here the song, its undo steps and, in a song folder, its versions are as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song counts as locked when it has a region lock, or stored region locks that cannot be read, as well as when a
  track, note, chord or section is locked. There is one such question for the plan editor, the workbench, the preview of a
  plan fix and the commands that make a song from a plan.
- **FR-002**: The preview of the plan editor MUST make the song with the chosen seed when the open song has locks, and check it
  with the rule that is used before saving. On a refusal it MUST show the reason of that rule (which lock, which bars, what
  to do) and keep Apply off. Apply MUST make the same check again and change nothing on a refusal. The check while the person
  types makes no song and does not name such a refusal. A refused preview still shows the outline of the plan.
- **FR-003**: Loading a plan in the workbench MUST make the same check before the song or its undo steps change.
- **FR-004**: The comparison of a workbench proposal MUST refuse a candidate that the rule used before saving would refuse,
  with the reason of that rule. Approval MUST repeat the check.
- **FR-005**: The record of locked material that the workbench compares MUST hold the region locks and the protected notes,
  controllers and chords inside locked sections and region locks. It changes when a note there changes or a region lock is
  added, changed or removed. It does not change for a note outside. A note is inside when any part of it sounds there. For a
  region lock that protects only the timing, or only pitch, loudness and expression, the record holds only that part.
- **FR-006**: For a song without locked sections and region locks, the record of locked material MUST be the same as before,
  byte for byte, because stored evidence holds its fingerprint.
- **FR-007**: A song without locks MUST be made from a plan byte for byte as before. A song with only track, note or chord locks
  MUST give the same music as before.
- **FR-008**: The proposals that the workbench offers MUST NOT include one that the comparison would refuse for a lock.
- **FR-009**: The preview of a plan fix MUST use the question of FR-001 and keep its present answers.
- **FR-010**: In a song folder, a change that only sets, changes or removes a region lock MUST leave the plan attached to the
  song, as every other lock change does (MG-328, FR-004). A change of
  notes still detaches it, outside the locked bars and, where the lock allows the change, inside them.

### Key Entities

- **Region lock**: a range of bars, some or all tracks, what it protects (notes, controllers, chords; all, timing only, or
  content only) and a reason.
- **Record of locked material**: a text that lists everything that is locked; two versions with the same text have the same
  locked material.
- **Proposal and comparison**: a small change to the song and its result, shown before approval.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all four places (plan editor and workbench, classic song and song folder) a plan that changes locked bars is
  refused before the song changes, with the lock named, in 100 % of the tested cases.
- **SC-002**: In the same four places a plan that leaves the locked bars alone is applied, and the locked bars and the region
  lock are unchanged.
- **SC-003**: Each of three kinds of proposal (loudness, transpose, phrase made anew), against a locked section and against a
  region lock, is refused at the comparison; one outside is approved.
- **SC-004**: For songs without locks, and for the record of locked material of songs without section and region locks, no byte
  differs from before.
- **SC-005**: Each of the three former faults, put back on purpose, makes at least one test fail.

## Assumptions

- The rule used before saving (MG-3558) is right and is not changed here. Its texts are used as they are.
- Compiling a plan drops the controllers of the song. The rule already knows this case and says so.
- Refused preview: the musician can change the plan or the seed, unlock the region, or leave the song as it is.
- The commands that make a song from a plan already refuse a plan that changes locked bars when they save (MG-3558,
  MG-3561); this stays, with the same texts. One answer changes through FR-001: a plan that leaves the locked bars of a song
  with only region locks alone was refused, because the lock itself was lost; now it goes through.
- Nothing here contacts a provider or sends anything.

## Dependencies

- MG-293 (workbench), MG-443 (region locks), MG-3558 (check before saving), all passed.
- MG-3931 (same branch): a classic song checks every change. Without it the refusals here are still shown.
