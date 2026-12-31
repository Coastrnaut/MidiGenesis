# Feature Specification: A pasted API key is never stored in a brief draft

**Feature Branch**: `feat/mg-4498-no-key-in-drafts` (first part from `feat/mg-4496-4498-audit`)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4498: "A pasted key is never stored in a brief draft (MG-447 FR-008; privacy): the brief panel hands every text to the periodic checkpoint unchecked."

## The fault in this version (read on 2026-12-23, not run)

The Composer's brief refuses to plan a song when a text looks like an access key, and says "remove it". But it hands every state of the brief to the periodic checkpoint first. So a key that was
pasted by mistake stands as plain text in the song's folder a few seconds later, before the person has read the message. It can then travel in a copy, a backup or an archive of the song.

The New song window has the same fault in another place. It keeps its own draft in the program's settings, and writes the whole brief and the title there unchecked: at Next, also when Next has just refused the brief because
of the key, and at Back, Cancel and closing (read on 2026-12-25 at c4f3744e99, not run). The privacy guide says that keys are never written to settings.

## Words

- **Key-like text** (ruling 371, one rule for every place that keeps text): "sk-ant-" in any case at any place, also directly behind a word, followed by at least 8 letters, digits, "-" or "_"; or another "sk-" in any case at the
  start of a word, followed by at least 16 such characters with at least one digit. A word starts where none of these characters stands before it. The brief refuses to plan with the same rule.
- **The mark**: "[secret]", which the program already writes where it left a key out.
- **Draft**: the state of the brief that the periodic checkpoint keeps in the song.
- **New song draft**: the title, the brief, the chosen composer and the location that the New song window keeps in the program's settings until the song is created.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default; all are reversible.

- Q: Is the brief kept without the key-like part instead of not at all? → A: No. A text that the person didn't write would be stored, and a cut in the wrong place could leave a part of the key (FR-001, FR-002).
- Q: Is the key-like text taken out of the field? → A: No. The person sees it and removes it; the message says so (FR-004).
- Q: Which text counts as a key? → A: The rule with which the brief already refuses to plan, so the two never disagree (Words).
- Q: Are old checkpoints cleaned? → A: No; it would change stored history. The edge cases say it.

### Session 2026-12-25

Unattended run: research settled the first two points (JPEND/W.md); the others were answered with the careful default and are reversible.

- Q: Does the feature cover the New song window's own draft? → A: Yes; the ledger says "any draft" (FR-007).
- Q: What happens to a key that an earlier version kept in the settings? → A: Only the key goes, at the first reading; the mark stands in its place and the rest of the draft stays kept (FR-008; ruling 371, which replaces the earlier answer that the whole draft goes).
- Q: Is only the brief left out of the New song draft, or the whole draft? → A: The whole; a draft without its text would replace the last good one (FR-007).
- Q: May a title with key-like text name a song? → A: No; it would become the name of a folder. Next and Create refuse it (FR-009).
- Q: Are key-like lyrics refused like the other texts of the brief? → A: Yes; otherwise planning would store what the draft may not (FR-010).
- Q: Does the protection wait for the owner's yes to new sentences? → A: No (engineering lead). The feature says it with sentences the program has already; clearer sentences and the privacy guide are a separate change (FR-006, FR-012).
- Q: What if the settings can't be written? → A: The key stays there; the window reads the value again, says that it is still there and where, and claims no removal (FR-011).
- Q: Which text counts as a key? → A: Ruling 371 (Words). It replaces the answer of 2026-12-23: a key pasted directly behind a word was missed, and "SK-Bratislava" was taken for one.
- Q: Is the location covered? → A: Yes; it can be typed into. The earlier reason for leaving it out (a folder the person already has) was not true (FR-007, FR-009).
- Q: Is the Plan editor covered, which starts from the brief as typed? → A: Not here. It is MG-5023, which joins together with this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My key doesn't land in the song (Priority: P1)

A person has a key in the clipboard and pastes it into the description by mistake. The brief says that it isn't kept while the key is in it. They remove the key, and the brief is kept again.

**Why this priority**: a key is a way to spend someone's money, and a song's folder is made to be copied and shared.

**Independent Test**: paste made-up key-like text, wait for a checkpoint, and look into the stored draft.

**Acceptance Scenarios**:

1. **Given** a kept description, **When** key-like text is added and a checkpoint runs, **Then** the stored draft doesn't hold it, and the last draft without it is still there.
2. **Given** scenario 1, **Then** the text stays in the field as typed, and the panel says that the brief is not kept and why.
3. **Given** scenario 2, **When** the person removes the key-like text, **Then** the message goes and the next checkpoint keeps the brief.
4. **Given** key-like text in the mood, the instruments or the wishes, **Then** the same holds.

---

### User Story 2 - My key doesn't land in the program's settings (Priority: P1)

A person pastes a key into the title or the description of the New song window by mistake. The window says that the new song isn't kept while the key is in it. Whatever they press next, the settings don't hold the key.

**Why this priority**: the settings outlive the window and the song, and nobody looks there for a key.

**Independent Test**: paste made-up key-like text into the window, press Next, then Cancel, and read the settings.

**Acceptance Scenarios**:

1. **Given** a New song draft without a key in the settings, **When** key-like text is added in the title, the location or a text of the brief and the person presses Next, Back, Create or Cancel or closes the window, **Then** the settings
   still hold the earlier draft, and no key.
2. **Given** scenario 1, **Then** the window says that the new song isn't kept and why, and doesn't repeat the key.
3. **Given** scenario 1, **When** the key-like text is removed, **Then** the note goes and the draft is kept again.
4. **Given** settings with a key from an earlier version, **When** the New song window opens, **Then** the key is gone from the settings and everything else of that draft is still there; the fields show the text with the mark where the key was.
5. **Given** a title with key-like text, **When** the person presses Next or Create, **Then** it is refused and no folder is made.
6. **Given** a brief with key-like lyrics that came from a file (the window has no field for lyrics), **When** it is checked, **Then** it is refused and the message doesn't repeat them.
7. **Given** settings with a key from an earlier version that can't be written, **When** the window opens, **Then** it says that the key could not be removed and where it is, and nothing says that it was removed.

### Edge Cases

- A New song draft in the settings that can't be read and holds key-like text: only the key is replaced by the mark, in the stored text itself; the rest stays. Known limit, not of this feature: the program starts empty after such a
  draft and writes the new one over it at the first Next, Back, Cancel or closing. MG-5021 keeps the unreadable draft aside.
- A key in an unreadable draft that is written with escapes for its letters: not found. The program never writes one like that.
- A copy that the program made of a damaged settings file (`.damaged-1` and so on) isn't changed; it can still hold a key of an earlier version.
- A key broken over two lines: a line break ends a key, as in the cleaning of requests, because joining the lines could take the person's next word. If fewer than 8 characters stand between "sk-ant-" and the break, the key is not
  recognised: it is stored, and the person isn't told. Otherwise a typed text is refused, and in an old draft the second line stays.
- A key as the genre: the genre is left open, because it is a name of the program's list.
- Ordinary words that have the shape of a key, for example "task-ant-hillside12" or "SK-drum-groove-120bpm": they are refused in the same way, and in an old draft the mark takes their place; the person writes them differently.
- The settings can't be written: the old key is still in them. The window says that it could not be removed, and names the settings (FR-011).
- Key-like text as the genre of a brief that didn't come from the window's list: refused, and the message doesn't repeat it.
- Key-like text in the location of the song: covered like the title. The field can be typed into, and it is part of the New song draft. A folder that really has such a name can't be used; the person chooses another one.

- A description over the size limit that also holds key-like text: not kept either, although the panel's first message is about the size.
- Someone types a key letter by letter: up to 7 characters after "sk-ant-", or up to 15 after another "sk-", can be kept; that is not yet a usable key.
- A draft with a key from before this feature: when the song is opened for editing, only the key gives way to the mark, and the next checkpoint stores that (MG-5023). Older checkpoints of that song keep the key.
- The person closes the song while key-like text is in the brief: the window asks, with "Go back" preset (MG-4942). At the end of a Windows session there is no question; everything but the key is kept in a file, if one can be written.
- A key of another shape (without "sk-") isn't recognised.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A brief that holds key-like text in any of its texts MUST NOT be stored as a draft, whatever its length.
- **FR-002**: The last draft without key-like text MUST stay as it is.
- **FR-003**: The panel MUST say that the brief is not kept and what to remove, for as long as this is so, and MUST NOT repeat the key-like text in the message.
- **FR-004**: The text in the fields MUST NOT be changed by the program.
- **FR-005**: The brief MUST be kept again from the first change that leaves no key-like text.
- **FR-007**: The New song window MUST NOT write a brief or a title with key-like text to the program settings, on Next, Back, Create, Cancel, Esc or closing. The last kept draft without key-like text stays, and the window
  says that the draft is not kept and why, without repeating the key-like text.
- **FR-008**: When a kept New song draft from an earlier version holds key-like text, only that text MUST be taken out of the settings, the first time the window reads it, also when it can't be read as a draft. The mark stands in its
  place, in the settings and in the fields; everything else of the draft MUST stay. The draft MUST NOT be deleted.
- **FR-009**: A title or a location with key-like text MUST be refused at Next and at Create, before a folder is made. The message names the title or the location and doesn't repeat it.
- **FR-010**: Key-like text in the lyrics or the genre of a brief MUST be refused where the other texts of the brief are refused. The message names the text and doesn't repeat it, and no other line of
  the panel repeats it either (the line about an artist, a fault of the lyrics, the notes; they come back when the key is gone).
- **FR-011**: After taking a key out the window MUST read the settings again. When the value isn't the cleaned one, when the settings report an error, or when a temporary copy is used in place of a damaged settings file, the window
  MUST say that the key could not be removed and where it is, and MUST NOT say that it was removed.
- **FR-013**: The rule for key-like text MUST be one function that every place uses that keeps text a person writes: the brief, the New song window, the notes on a candidate, and the plans of MG-5023.
- **FR-012**: The feature itself MUST use sentence patterns the program has already; only the name of the text and the place are filled in anew. New sentences are a separate change that waits for the owner.
- **FR-006**: The privacy guide MUST say so where it lists what the song keeps (part of the separate change of FR-012).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For key-like text in each of the fields a person can type into (title, location, description, mood, instruments, constraints), 0 stored drafts hold it after a checkpoint, and the settings value `quickstart/draft` does not hold it after Next, Back, Create, Cancel and close.
- **SC-002**: 100 % of briefs and New song drafts without key-like text are kept as before.
- **SC-003**: After the New song window has opened once, 0 settings values `quickstart/draft` from an earlier version hold key-like text, unless the settings can't be written; then the window says so in 100 % of cases. 0 characters
  other than the key are lost from such a draft at that moment.
- **SC-004**: 100 % of titles, locations, lyrics and genres with key-like text are refused, and 0 messages repeat the text.

## Assumptions

- Plan song, the AI song flow and the final step of the quick start already refuse key-like text (the lyrics with FR-010). The New song window's own kept draft does not, and is part of this feature. The Plan editor, which starts from
  the brief as typed, and the plan text do not either: the check in the Plan editor's store is MG-5023, which joins together with this feature.
- Texts outside the brief, such as the sentence for an AI action, have their own rules and are not part of this feature.
- Cleaning old checkpoints is not part of this feature.
