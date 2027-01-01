# Feature Specification: A song with a damaged newest draft still opens at its accepted version

**Feature Branch**: `feat/checkpoint-keeps-drafts`

**Created**: 2026-12-31

**Status**: Draft

**Input**: MG-4743: "A song whose newest saved draft is damaged doesn't open. It opens at its accepted version and says so; switching to such a branch does the same." Adapted from the folder `4743-mg-4743-damaged-draft-opens` of the unfinished line (95339387f7) to the program of today and to MG-4387 and MG-5220 on the same branch.

A **draft** is what the studio saves beside a branch between accepted versions: the song text in the editor, the brief, the composer session. A draft is **damaged** when its stored bytes are no longer those that were saved. It is **unreadable** when it is damaged, or when its bytes are whole but are no draft.

On main today one damaged newest draft stops the whole song. Opening is refused with the draft's read error, and so is switching to a branch whose newest draft is damaged, although every accepted version is whole.

## Clarifications

### Session 2026-12-31

Decided with documented, reversible defaults under the standing rule for autonomous work. The answers of 25 and 26 December on the older line hold where they are not named here.

- Q: Does a song whose only damage is a draft open for writing? → A: No. Any stored damage opens the song for reading only, as MG-4049 decided. The table "Which damage stays read-only" gives the reasons.
- Q: What does the person need to know for a later recovery? → A: The branch, when the draft was saved, the name of its record, that its bytes are in the song folder, and what a draft can hold. What this one holds is unknown.
- Q: Is an older whole draft put in place of the damaged one? → A: Yes, the newest one that can be read (MG-4387). The sentence says that it is an older one and when it was saved.
- Q: Several records can hold the same damaged draft, because Pause and Resume name it again. Which one is told? → A: The first: that is when the text was saved.
- Q: A damaged song opens on main, whatever branch was in front last. Is a damaged draft of another branch named? → A: Yes. Every damaged draft of the song is named at opening, each with its branch.
- Q: In which time is the draft's time told? → A: In UTC, with the letters UTC, because the damage report beside it does so and the record in the song folder has the same time.
- Q: How long is a draft named that is whole but is no draft? → A: Until a newer draft with a typed text is stored on its branch. When there is an older draft with a typed text, that happens at once: the first opening for writing names the foreign draft, shows the older one and stores it again as the window's start record. So the foreign draft is named at that first opening and no more. An opening for reading only stores nothing, and the next opening names it again. Without an older typed text it is named at every opening until something is typed and stored.
- Q: A status line always leaves a line in the list of notices. Does that count as a second notice? → A: No. The whole sentence stands in one warning; the status line says in a few words that there is an unreadable draft and on which branch.

- Q: What happens when the look at the saved text itself fails, not only one draft? (Lead, 31 December) → A: The song opens with its music all the same. The window says that the saved text couldn't be checked, shows none of it as today's, and leaves the bytes alone. The same holds for a change of the branch.
- Q: What do the window's own records hold while the newest text is damaged or couldn't be checked? → A: No text, so that they hide nothing. What the person types from then on is stored on its own and never joined to an older text. When the stored text can be read again, a record holds both.
- Q: An answer arrives for a branch that isn't in front, and its newest text is damaged. Is it stored there? → A: No, it is refused with the reason, as for any other failed save. Nobody would see that an older text stands for the damaged one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song opens (Priority: P1)

A musician opens a song after a disk fault. The newest draft is damaged; the versions are whole. The song opens at its accepted version. The window says which draft could not be read, that its bytes are kept, and which version is heard.

**Why this priority**: today the musician reaches none of the song's music because of one unsaved text.

**Independent Test**: damage the bytes of the newest draft in a closed song folder, open the folder in the studio window, compare the music with the accepted version and read what the window says.

**Acceptance Scenarios**:

1. **Given** a song folder with two versions and a damaged newest draft, **When** it is opened, **Then** it opens, the music is that of the newest version, and one notice names the draft's branch, time and record, and the version that is heard.
2. **Given** a whole main and a branch whose newest draft is damaged, **When** the song is opened, **Then** main is shown and the notice names that branch.
3. **Given** that open song, **When** the musician switches to that branch, **Then** the switch succeeds, its newest version is shown, the status line says that a draft of that branch could not be read, and there is no second warning.

---

### User Story 2 - The older draft is offered (Priority: P1)

Before the damaged draft the musician had saved others. The newest of them that can be read is in the editor, and the window says that it is an older one, of which branch and when it was saved.

**Why this priority**: an older text taken for the newest one is lost work that nobody notices; an older text that nobody mentions is lost work too.

**Independent Test**: save a draft, save a second one, damage the second, open the song, and compare the editor with the first draft and the sentence with its time.

**Acceptance Scenarios**:

1. **Given** a whole older draft under the damaged one on the branch in front, **When** the song is opened, **Then** the editor holds the older text and the sentence says that an older draft of that branch is shown instead, with its time.
2. **Given** the same on another branch, **When** the song is opened, **Then** the sentence says that an older draft of that branch can be read, with its time, and that it is shown when the musician switches to it.
3. **Given** no older draft that can be read, **When** the song is opened, **Then** the editor stays empty and no older draft is mentioned.

---

### User Story 3 - The damaged bytes are kept (Priority: P1)

The musician wants somebody to try to recover the text later. Whatever they do in the opened song, the bytes stay.

**Why this priority**: the bytes are all that is left of the text.

**Independent Test**: compare the song file, and the bytes and the number of drafts in it, from before the opening with those after the window has closed.

**Acceptance Scenarios**:

1. **Given** the opened song of story 1, **When** the musician types in the editor, tries to save an edit and closes the window, **Then** the edit is refused with the reason, and the song file is the same byte for byte.
2. **Given** that song, **When** it is opened again, **Then** the draft is named again.

---

### User Story 4 - The damage report says that it is a draft (Priority: P2)

The musician or a helper asks what is damaged. The report of the window and of the commands calls the damaged part a saved draft, with its branch, time and record, and not a part that "no version uses".

**Why this priority**: "no version uses it" sounds as if nothing were lost.

**Independent Test**: ask for the song's damage report with one damaged draft and read the line.

**Acceptance Scenarios**:

1. **Given** a damaged draft, **When** the report is made, **Then** its line names the draft's branch, time and record.
2. **Given** a damaged part that is neither in a version nor a draft, **When** the report is made, **Then** its line is the one of today.

### Edge Cases

- The draft's bytes are whole but are no draft (another program wrote them): that is no damage. The song opens for writing, with the sentence and the older draft as in stories 1 and 2. That first opening for writing stores the older text again, so the next one says nothing more about the foreign draft.
- More than three unreadable drafts: the newest three are named, the others are counted.
- A newer record without a draft, or the studio's own start record, lies on a damaged draft: the draft is named all the same.
- An older draft is damaged and the newest is whole: the newest is restored as always; the damaged one is named, without the words about an older draft.
- The newest version is damaged too: the song opens at the newest whole version (MG-4049), and the sentence names the version that is heard.
- The song was saved by an older program and is damaged: it is refused as today (MG-4049), because it can't be shown without being changed first.
- The song file can't be read at all: the opening is refused as today.
- The look at the saved text fails (one of its records is no record any more, or a read fails): the song opens, the sentence of FR-010 comes, and the editor is empty.
- The newest text gets damaged while the song is open for writing: at a switch to its branch the older one is shown and named as older, and the window's records hold no text until the person types.
- The person types something after that: only this is stored. The damaged draft and the older one stay in the file. At the next opening the check finds the damage and names the draft; the older one is hidden by the new text (first limit of MG-5220).
- A song without unreadable drafts: nothing is said.

## Which damage stays read-only

MG-4049 has one rule: a song file in which the check finds damage is opened for reading only, and nothing is stored in it. This feature doesn't change the rule. It changes what a damaged **draft** does to the opening: no longer a refusal, but the same read-only opening as for other damage.

| What is damaged | How the song opens | Why |
|---|---|---|
| Music, plan, locks or another part of an older version | for reading only, at the newest version | MG-4049: new work must not go into a file that is known to lose data |
| A part of the newest version | for reading only, at the newest whole version | the same |
| A draft, on any branch, newest or not | for reading only, at the newest version, with the draft named (**new**: refused until now when the draft was the newest of its branch) | One damaged part is a sign that the file or the disk is failing, whatever the part held. A window that may write would also put its own start record and later drafts over the damaged one. The ways on are the same: look at it, restore a backup, save a recovery copy |
| The record of a draft (its time or name is destroyed) | for reading only, at the newest version, and FR-010's sentence instead of the draft's name | the check of the file finds the destroyed record, so the same rule holds |
| Nothing; a draft is whole but is no draft | for writing, with the draft named | nothing was lost in storage; another program wrote it |
| The song file as a whole, or a song of an older format | refused as today | there is nothing that can be shown without changing the file |

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song whose only fault is an unreadable draft MUST open, and the music shown MUST be the accepted version that would be shown without that draft.
- **FR-002**: Switching to a branch whose newest draft is unreadable MUST succeed in the same way.
- **FR-003**: The window MUST name each unreadable draft that it finds with the name of its branch, the time and the name of the first record that holds it, say that it was not restored, what a draft can hold and that its bytes are kept in the song folder, and say which version of which branch is heard. At opening this is one warning in the list of notices, and a few words in the status line. A draft that a warning has named MUST NOT get a second warning during the same opening; a switch to its branch says it in the status line.
- **FR-004**: The newest draft of the branch that can be read MUST be in the editor, and the sentence MUST say that it is an older one, with its branch and its time. For a branch that is not in front the sentence MUST say that it is shown after switching to it (not for an archived branch, to which nobody can switch).
- **FR-005**: The bytes and the records of an unreadable draft MUST be the same before the opening and after the window is closed. A song file with damage MUST stay the same byte for byte.
- **FR-006**: A song with damage of any kind MUST open for reading only, by the rule of MG-4049 and the table above. A draft whose bytes are whole but are no draft MUST NOT count as damage.
- **FR-007**: In a song with damage every damaged draft MUST be named at opening, on every branch and also under newer records.
- **FR-008**: The damage report of the window and of the commands MUST call a damaged draft a saved draft, with its branch, time and record.
- **FR-009**: Songs without an unreadable draft MUST open, switch and save as before, with the same records, and with no additional read of the song file.
- **FR-010**: When the look at the saved text of a branch fails, the opening and the change of the branch MUST succeed with the music. The window MUST say in one warning that the saved drafts couldn't be checked, with the reason, that what is stored is kept, and which version is heard, and in the status line in a few words. The warning comes once for each branch during an opening of the song; at a further switch to that branch only the status line says it. The recovery check MUST say it too, with the reason, when its own look at the drafts fails for another cause than damage of a draft. It MUST NOT show any of that text.
- **FR-011**: While a newer text of a branch is damaged or couldn't be checked, no record that the window makes by itself (start, stage, timer, close) MUST hold an older text or anything built on it. What the person types then MUST be stored. An answer for a branch that isn't in front MUST be refused, and the status of the composer MUST say the reason in words, with the code after them.

### Key Entities

- **Unreadable draft**: the first record that holds it, the name of its branch, the reason, and the time of the older draft that stands in for it, when there is one. It is found at opening or switching and never stored.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a damaged newest draft on any branch, 10 of 10 openings and switches show the accepted version (today 0).
- **SC-002**: The song file has the same bytes before the opening and after the closing.
- **SC-003**: Per opening each of the three newest unreadable drafts stands in exactly one warning, with branch, time and record; the others are counted there.
- **SC-004**: Each planted fault makes a test fail: a failed look at the text stops the opening or the switch; the start record holds the older text over the damaged one; the opening refuses; the switch refuses; the draft isn't named; the older draft comes without a word; the time is that of a later record; a draft on another branch or under a newer record isn't named; the song opens for writing; the report says "no version uses it".

## Assumptions

- Repairing the text inside a damaged draft is not part of this feature.
- Which older draft is offered, and that a pause names a damaged draft again without reading it, is MG-4387. That nobody writes a new text made from an older one while a newer one is damaged is MG-4387 too.
- MG-1638 owns the sentences about a restored song text that doesn't compile; MG-5220 those about texts that an earlier opening hid; MG-4049 the read-only opening. MG-4114's report gets one more case (FR-008); its other words stay.
- The commands `checkpoint.latest` and the plan for resuming a session still answer a damaged newest draft with the read error. They name the fault, and neither stops the song from opening.
- No model, network or provider is involved, and nothing new is stored.
