# Feature Specification: A promotion names what changed in the song since the draft (MG-4737)

**Feature Branch**: `feat/mg-4736-4737-lost-changes`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "Promoting a branch or draft whose chords or plan changed underneath stays allowed (MG-1240 FR-006), but
must not be silent. Report it on every route (MCP, midigenesis_ws, studio, the window's Run controls and its other accept routes),
naming what changed and where, with existing wording where there is any."

## Background

A draft is written against the song as it was. While the draft waits, the song's chords, key, metre or plan can change. Promoting the
draft then puts notes into a song they were not written for. That is allowed, because the person may want it (MG-1240 FR-006).

(State of 2026-12-25. On main since then: the window's other accept routes ask about what another writer changed, MG-5308, MG-5350 and
MG-5370; Promote draft goes through the shared merge and asks about places that may sound wrong, MG-4704. The command lines and MCP are still
silent, and no route names the plan or newer notes that would go.)

Today only one question of the studio window says so, and only for chords. The command lines and the MCP tool promote without a word,
although the program works the finding out each time. "Promote draft" in Run controls never looks. No route mentions the plan.

A second case is worse. An assistant can send an old score together with the newest version token (research report R274; MG-4736,
research R4). The draft then looks as if it had deleted every note that was added after the old score, and promoting it takes these
newer notes out of the song without a word.

**Border with MG-2618** (open, extends MG-654): this feature owns what changed in the song underneath a promotion. MG-2618 keeps the
musical clashes between two sets of notes (parallel fifths, colliding registers, chord fit) in its AC-2 and AC-7, and its AC-1 and AC-3
to AC-6. The "chords changed" share of AC-2 and AC-7 is delivered here.

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions; the first from the engineering lead)

- Q: Does this feature cover a draft that takes newer notes out? → A: Yes; the person sees before promoting which newer notes would go
  (FR-009).
- Q: How is such a draft told from one that rewrites a part on purpose? → A: Only a draft that has none of the note changes since some
  older version counts; one that keeps any of them does not (FR-009). The sentence states a fact, not a reason.
- Q: Does a finding ever stop a promotion? → A: No (FR-005).
- Q: Do merges get the same report? → A: No, they keep theirs (FR-008).
- Q: How far back are older versions looked at? → A: All of the last 50 versions before the common one, or all there are. A version that does
  not fit does not end the search, because an undo or a change back can make an older one fit. The oldest that fits is named (FR-009).
- Q: What if the draft or the song changes while the question of Promote draft is open? → A: A changed draft is not promoted; the person is
  told and asks again. A changed song is named in a question of its own, as MG-5308 (on main since) does it (FR-010, changed 2026-12-31).
- Q: What of a draft that keeps even one of the newer note changes? → A: It is not named, whatever else it takes out: the program cannot
  tell it from a rewrite on purpose (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Promoting by command or MCP names the change (Priority: P1)

A person or an assistant promotes a draft over MCP, with `midigenesis_ws` or with `studio`. The answer says which parts and bars were
written for other chords, another key or another metre, and what changed in the plan. The promotion goes on.

**Why this priority**: these routes are silent today.

**Independent Test**: a draft writes bass in bars 3-4, the song's chords change there, and the draft is promoted by each route.

**Acceptance Scenarios**:

1. **Given** a draft with new bass notes in bars 3-4 and other chords in the song's bars 3-4 since, **When** the promotion is previewed,
   **Then** the answer names "Bass", bars 3-4 and the changed chords.
2. **Given** the same, **When** it is applied, **Then** the draft is promoted and the answer names the same.
3. **Given** a plan whose tempo and section "Chorus" were changed in the song since the draft, **When** the draft is promoted, **Then** the
   answer says that the plan changed and names the tempo and the section.

### User Story 2 - The studio window names the change (Priority: P1)

A person promotes in the window: Promote draft in Run controls, Promote candidate, Accept part, or Accept in the A/B panel. The window
shows the same facts in the same words.

**Why this priority**: Run controls promotes a whole session's work without ever looking.

**Independent Test**: the same planted song is promoted by each window action, and the text the person sees is read.

**Acceptance Scenarios**:

1. **Given** the song of story 1, **When** Promote draft is used in Run controls, **Then** its question and the message after it name the bass and bars 3-4.
2. **Given** the same song, **When** the question of Promote candidate or of the A/B panel, or the preview of Accept part, is shown,
   **Then** it names the bass and bars 3-4 before the person decides.
3. **Given** a changed plan, **When** any of these is used, **Then** its text names what changed in the plan.

### User Story 3 - Newer notes do not disappear unseen (Priority: P1)

A person is about to promote a draft that was made from an older score. Before they decide, they read which newer notes would go: the
parts, the bars and how many, and since which version the draft has none of the song's changes.

**Why this priority**: this is lost work, and the person is the only one who can notice it.

**Independent Test**: the song gets two new lead notes; a draft made from the score before them is stored with the newest token; each
route's preview or question is read.

**Acceptance Scenarios**:

1. **Given** a draft made from the score before the newest lead notes, **When** its promotion is previewed, or the window asks about it,
   **Then** the text names "Lead", the bars and the number of notes that would go, and the version the draft is behind.
2. **Given** the same, **When** the person promotes all the same, **Then** it is done, and the answer names the notes again.
3. **Given** the song of 1 in which a bass note was changed and put back since, by hand or with an undo as the last step, **When** the
   promotion is previewed, **Then** the text names the same lead notes and the same version.
4. **Given** the question of Promote draft in Run controls is open, **When** the draft changes before the answer Yes, **Then** nothing is
   promoted, the message says that the draft changed, and a second press asks about the new version. **When** the song changes instead,
   **Then** a second question names what changed in it (MG-5308): No leaves the song as it is, Yes counts for that version.
5. **Given** a draft that rewrites one part and keeps the song's other newer changes, **When** it is promoted, **Then** nothing is said
   about newer notes.

### User Story 4 - No warning without a cause (Priority: P2)

A person whose song did not change under the draft sees no new text.

**Why this priority**: a warning that always shows is not read.

**Independent Test**: promotions of a draft on an unchanged song, and with changes elsewhere, give the answers they gave before.

**Acceptance Scenarios**:

1. **Given** a song that did not change since the draft, and a draft that keeps the song's newest notes, **When** it is promoted by any route, **Then** the answer has no new
   field and no new sentence.
2. **Given** chords changed only in bars where the draft wrote nothing, or a draft that wrote only drums, **When** it is promoted, **Then**
   no part is named.
3. **Given** a plan that is only detached because notes were edited, **When** the draft is promoted, **Then** no plan change is named.

### Edge Cases

- The draft and the song changed the plan in different ways: refused as a conflict as before; the report names the plan change too.
- The draft already has the same new chords or the same new plan: nothing is named.
- A plan was added or removed in the song: named as added or removed.
- The song's plan cannot be read: named as changed, without details.
- A promotion refused for conflicts: the report still names the change, because the person has to decide what to do next.
- Many parts or many plan changes: one-line texts in the window name the first ones and count the rest; the report lists all.
- Only part of a draft is accepted: only the accepted tracks and bars count.
- The draft adds a note under the number that a newer note of the song has: the newer note still counts as going, because notes are
  compared by what they are and not by number.
- A draft that only removes what the song's last version added looks exactly like one made from an older score. The sentence states the
  fact and does not guess the reason.
- An older version cannot be read: the search for older versions ends there, and the promotion goes on. What was found up to there is
  named.
- The last change of the song was undone, or changed back by hand: the versions before it are looked at too.
- A draft made from an older score to which even one of the newer notes was added is not named, although its other newer notes go. This is
  a known limit; the follow-up MG-4772 lets the sender name the version.
- An edit of the person that waits to be stored when Promote draft is pressed: it is stored before the question, also when the answer is No.
- A command that promotes at once, without its preview: the newer notes are named in the answer afterwards. The version before stays in
  the history and can be restored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A promotion MUST report each part whose promoted notes were written for other chords than the song now has there, with the
  part's name, its bars and both sets of chords (the finding of MG-1240).
- **FR-002**: A promotion MUST report each part whose promoted notes would sound in another key or metre than in the draft, with its name
  and bars (the finding of MG-3050).
- **FR-003**: A promotion MUST report that the song's plan changed since the draft started, naming what changed: added, removed, or the
  plan's parts, and for sections, harmonies, themes, phrases and tracks the names. A plan that the draft has in the same form, or that was
  only attached or detached, MUST NOT count.
- **FR-004**: These routes MUST report it, in the preview and after applying where they have both: MCP `song.promote`, `midigenesis_ws
  promote` (text and JSON), `studio branch promote`, `studio proposals accept`, and in the window Promote draft (Run controls), Promote
  candidate, Accept part (Candidate decisions) and Accept in the A/B panel.
- **FR-005**: The report MUST be advice only: no finding stops a promotion, and each refusal keeps its code. The refusal of FR-010 is about
  versions the person was not asked about, not about a finding.
- **FR-006**: Existing sentences MUST be used where there are any; the plan gets one new sentence in the same form. All routes MUST use
  the same words, apart from the shortening in the window.
- **FR-007**: When nothing changed underneath and the draft takes out no newer notes in the sense of FR-009, no answer, field or text MUST differ from before.
- **FR-008**: Reports of merges (not promotions) MUST stay as they are, also for tracks on the percussion channel.
  (Newer notes are added to them by MG-4929.)
- **FR-009**: A promotion MUST report the newer notes it takes out when the draft has none of the changes made to the song's notes since
  an older version: the parts, their bars, the number of notes, and that version. All of the last 50 versions before the common one MUST
  be looked at, and the oldest that fits MUST be named. A draft that keeps even one of the newer note changes MUST NOT be named. Every
  route of FR-004 MUST name the notes **before** the person promotes (preview, dry run or question), Promote draft in Run controls
  included. A command's preview can be skipped; the answer after promoting MUST then name them.
- **FR-010**: Promote draft in Run controls MUST promote exactly the versions of the draft and the song that a question was about. When
  the draft has changed since, it MUST be refused with the existing stale code, change nothing and say so. When the song has changed since,
  what changed MUST be named and asked first (MG-5308); without a Yes nothing changes. The later question about places that may sound wrong
  (MG-4704) names its own version of the draft. Edits that wait to be stored MUST be stored before the question.

### Key Entities

- **What changed since the draft**: the parts over changed chords, the parts over another key or metre, the changes
  of the plan, and the newer notes that would go.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song, 8 of 8 routes of FR-004 name the part and its bars.
- **SC-002**: On a song with a changed plan, 8 of 8 routes name what changed.
- **SC-003**: On an unchanged song, the answers of all 8 routes have no new field or sentence.
- **SC-004**: For each route, taking its report out again makes that route's test fail.
- **SC-005**: With a draft made from an older score, 8 of 8 routes name the newer notes before anything is promoted, also after a change back
  and after an undo.
- **SC-006**: Ending the search at the first version that does not fit, or promoting without comparing the versions shown, makes a test fail.

## Assumptions

- "Since the draft" means since the version that the song and the draft have in common, as the merge already works it out.
- No guide is changed. New visible wording is listed for the owner.
