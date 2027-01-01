# Feature Specification: A part made for one section is not placed under another without a word (MG-4967)

**Feature Branch**: `feat/mg-4967-4968-moved-section`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "a proposal that adds a track can land under the wrong section without a warning"

## Background

A song has four sections of 4 bars, A B C D, over the same chords. An assistant proposes a bass for C, bars 9-12. Meanwhile the person swaps B
and C. The proposal is then accepted on the newest song: the bass that was made for C plays under B. Chords, key, metre and the bar numbers of
the section borders are the same as before, and the track is new, so none of today's comparisons finds a difference. The song's history keeps
the older version, but nobody is told.

A section that was only given another name is no reason to stop a proposal; that was decided in MG-1238 and stays.

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions)

- Q: How is a rename told from a move? → A: By the old name: when it stands now where no section of that name stood before, the section moved;
  when it stands nowhere new, it was renamed or removed (FR-002).
- Q: What counts in a song without sections? → A: Music that now stands in other bars, compared bar by bar. A changed note alone does not
  count, because MG-1239 and MG-2169 allow such edits (FR-003).
- Q: Is a promotion refused? → A: No. MG-1240 allows it; it is named beside the other changes since the draft (FR-006).
- Q: Which bars of a promotion count? → A: The bars of the notes that the promotion takes, not the whole draft (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A proposal for a moved section is refused (Priority: P1)

A person accepts a proposal on the newest version of the song after sections were swapped, moved or put in front.

**Why this priority**: it is the case in which a part lands in the wrong place.

**Independent Test**: a song with sections of equal length over one chord loop, a proposal with a new track for one section, two sections swapped.

**Acceptance Scenarios**:

1. **Given** the song of the background with a bass proposed for C in bars 9-12 and B and C swapped, **When** the proposal is accepted on the
   newest version, **Then** it is refused because its context changed, the text says "sections bars 9-12: was C, is B", and nothing is stored.
2. **Given** the same song, **When** a section of 4 bars is put in front instead, **Then** the proposal is refused in the same way.
3. **Given** the same song, **When** section C is only renamed to "Refrain", **Then** the proposal is accepted as before.
4. **Given** the same song, **When** sections that lie after bar 12 are swapped, **Then** the proposal is accepted as before.
5. **Given** a song without sections in which the music of bars 5-8 and 9-12 was swapped, **When** a proposal with a new track for bars 9-12 is
   accepted, **Then** it is refused, and the text says in which bars that music stands now.
6. **Given** a song without sections in which only a note of another track was edited, **When** the proposal is accepted, **Then** it is accepted
   as before.

### User Story 2 - The approval inbox makes no replacement in the wrong place (Priority: P1)

A person asks the approval inbox to carry a waiting candidate onto the newest version, or an assistant's task does so.

**Why this priority**: the replacement looks as if it had been made for the newest song.

**Independent Test**: a waiting candidate for a track that is empty in both sections, two sections swapped, "carry onto the newest version".

**Acceptance Scenarios**:

1. **Given** such a candidate, **When** a replacement is asked for, **Then** there is none, the reason names bars, old and new section, and the
   candidate still waits.
2. **Given** only another name for the section, **When** a replacement is asked for, **Then** it is made as before.

### User Story 3 - A promotion says it (Priority: P2)

A person or an assistant promotes a draft or a candidate into a song whose sections have moved since.

**Why this priority**: promotions stay allowed when the song has changed (MG-1240, MG-4737), so the person must be told.

**Independent Test**: the song of story 1, promoted instead of accepted.

**Acceptance Scenarios**:

1. **Given** B and C swapped since the draft, **When** the draft is promoted, **Then** the report before and after says that other sections
   stand where the draft writes, with bars, old and new section, and the promotion is still possible.
2. **Given** no moved section, **When** the draft is promoted, **Then** the report is as before.

### Edge Cases

- Two sections have the same name (Verse, Chorus, Verse): a bar that had "Verse" and has "Verse" is the same.
- One of two sections named "Chorus" gets another name: the other one stands where it always stood, so nothing moved.
- A section is deleted or split and its name stands nowhere new: this rule says nothing; the changed borders are reported as before.
- A section without a name is told apart by its type; without both it counts as no section.
- A section is moved and renamed at the same time: see Known limits.
- A bar of a song without sections that has no notes says nothing about what stood there.
- One bar alone, without sections: see Known limits.
- The song has not changed since the proposal: nothing is compared.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every bar that a proposal writes in, the section that stood there when the proposal was made MUST be compared with the one
  that stands there now.
- **FR-002**: A bar's section has moved when the names differ and the old name now stands at a place where no section of that name stood before.
  Another name alone MUST NOT count.
- **FR-003**: Where no section stood when the proposal was made, a bar has moved when its notes differ from before and its old notes now stand,
  with the same tracks, pitches, places in the bar and lengths, in a bar where they did not stand before, and a bar beside it has moved by as
  many bars. Other edits of tracks that the
  proposal does not touch MUST NOT count (MG-1239, MG-2169).
- **FR-004**: Every route that refuses a proposal because its context changed MUST also refuse it for a moved section, with the same code, and
  name bars, old and new section. Nothing is stored and nothing is sent.
- **FR-005**: The approval inbox, the task actions and the automatic carrying onto a newer version MUST NOT make a replacement for a moved
  section; the reason names bars, old and new section, and the candidate stays.
- **FR-006**: Promotions MUST stay allowed and MUST name moved sections before and after, on every route of MG-4737.
- **FR-007**: Without a moved section, all answers MUST be as before.
- **FR-008**: The feature MUST list every route that places a proposal, a candidate or a draft on a newer song, and what it does.

### Known limits

- **Moved and renamed at once** (the likeliest). Sections A B C D of 4 bars; a bass is proposed for C in bars 9-12. Before accepting, the person
  swaps B and C and calls the old C "Hook": A Hook B D. No section is called C any more, so this looks like a rename. What the person sees:
  the list of proposals says that the proposal fits, accepting says "accepted" without a warning, and the bass plays in bars 9-12, now under B. The
  inbox makes its replacement and a promotion reports nothing about sections. The way back is undo or the older version in the history. If the
  sections have different lengths, their borders move too, and the proposal is refused as before with "sections bars N".
- **A single moved bar in a song without sections.** Bars 3 and 7 change places and a bass was proposed for bar 7. No bar beside it moved with it, and the
  same notes elsewhere can be a repeated note, so the bass is placed in bar 7 and nothing is said.
- **A merge of a whole branch.** On the branch "idea" a bass was written for C in bars 9-12, and in the song B and C have changed places. The merge
  takes the bass into bars 9-12, under B. Its report names conflicts and parts to look at again, but not the moved section.

### Key Entities

- **Moved section**: bars, the section that stood there, and the one that stands there now; without sections, the bars in which the music
  stands now.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the example of the background, 0 of the refusing routes and the inbox place the bass, and 0 of the promoting routes are silent.
- **SC-002**: 100% of the accepted cases in stories 1 and 2 (rename, change after the last bar, ordinary edit) stay accepted.
- **SC-003**: With today's comparison put back, the tests of all three stories fail.

## Assumptions

- Moving the part along with its section is not part of this feature; the person makes it again on the newest song.
- Merges of whole branches keep their report; there, sections are part of what is merged.
- The research proposed to refuse any changed note of any track when a song has no sections. That would refuse edits that MG-1239 and MG-2169
  allow, so only moved music counts (reversible decision).
- New visible wording is listed for the owner.
