# Feature Specification: An access key in the plan text is stored nowhere

**Feature Branch**: `feat/mg-5023-plan-text-key`

**Created**: 2026-12-26

**Status**: Draft

**Input**: Ledger MG-5023: an access key typed or pasted into the plan text still goes into the song's drafts, because MG-4498 covers only the brief. Same check, same behaviour and same sentences as MG-4498. List every place that stores the
plan text. A plan text stored earlier with a key must not be lost without a word. Added on 2026-12-26: a brief with a key that is already in a song is written again by each checkpoint, and the Plan editor stores it too.

## Words

- **Key-like text**: the one rule of MG-4498 (ruling 371): "sk-ant-" in any case at any place with at least 8 letters, digits, "-" or "_" behind it; or another "sk-" at the start of a word with at least 16 such characters and a digit. An invisible character
  between two of them is read over, as in the cleaning of requests. In a plan text a written-out escape such as `\n` ends a word.
- **Plan text**: the MGL text in the plan panel. **Plan**: the form of the Plan editor (name, description, genre, mood, key, tuning, instruments, constraints, sections).
- **Draft**: a text that the song keeps between two versions, for each branch. The **checkpoint** stores all drafts of a branch together.
- **The mark**: "[secret]", which stands where a key was taken out.

## Every place that stores a plan text or a plan

| # | Place | What happens with key-like text | Requirement |
|---|---|---|---|
| 1 | The song's draft of the plan text (each change, Save draft, the text of another window, a text typed before the song was open, a branch switch, Edit here) | refused; the last draft without a key stays | FR-001 |
| 2 | The song's draft of the brief, whichever way it comes | refused in the same way; MG-4498 has the panel | FR-001 |
| 3 | The record of an interrupted AI run, which holds the plan text | the run doesn't start; the record is refused, too | FR-001, FR-004 |
| 4 | A version of the song made from a plan text: Apply, the command line (also `auto run` and `auto album`), the import of a plan file, a song added to an album from a plan file, the repair of a register, and the source text kept with it | refused before anything is written | FR-003 |
| 5 | A candidate that an AI host makes over MCP from a plan text, for the song or in a session (a session's candidate can be proposed to the song) | refused before anything is written | FR-003 |
| 6 | The recovery file of a song without a folder, which keeps an applied plan | the plan isn't applied | FR-003 |
| 7 | A plan of the Plan editor: saved, changed, copied as an alternative, started | refused with the field's name | FR-005 |
| 8 | The person's repair of a refused AI plan | refused | FR-006 |
| 9 | A file kept aside in the song's folder | written only without a key: MG-4942 | none here |
| 10 | The saved descriptions (prompt history) | refused already: MG-450 | none here |
| 11 | The New song draft in the program's settings | MG-4498 | none here |
| 12 | Every checkpoint, whoever writes it: also resuming a session and "Save and close" of a session, which carry on the drafts of the checkpoint before | an old key is taken out | FR-009 |
| 13 | A checkpoint that the command line is asked to write (`checkpoint.create`) | refused before anything is written | FR-009 |

## Clarifications

### Session 2026-12-26

No person was asked; these are the careful defaults, open to change.

- Q: Is a typed text with a key stored without the key, or not at all? → A: Not at all, as in MG-4498: the song would otherwise hold a text that differs from the panel without a word. The text stays in the panel (FR-001, FR-002).
- Q: What happens to the rest of a text that an earlier version stored with a key? → A: It stays, in the song and on the screen; only the key gives way to the mark (FR-007).
- Q: Are versions, saved plans and older checkpoints rewritten? → A: No, they are the song's history. The spec names it as a known limit (Edge Cases).
- Q: Is the rule asked for every draft of the song? → A: Only for the three that hold a text of the person, so the saving of other work can't be stopped (FR-001).
- Q: Does the Plan editor name the field? → A: Yes, by its position in the plan, as its other refusals do (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My key doesn't land in the song with the plan text (Priority: P1)

Someone pastes a text into the plan panel and an access key is in it. The song's folder never holds the key.

**Why this priority**: a song's folder is copied, backed up and shared; a key in it can be used by others.

**Independent Test**: a song on disk and a made-up key; type it in the plan panel, run a checkpoint, read what the song has stored.

**Acceptance Scenarios**:

1. **Given** a song with a stored plan text, **When** key-like text is added in the plan panel and the checkpoint runs, **Then** the stored plan text is the one from before, and the panel says that the text isn't stored, why, and that it is only in
   this window. The message doesn't repeat the key.
2. **Given** such a text, **When** the person presses Save draft or Apply, **Then** it is refused and says why, and the song has no new version.
3. **Given** such a text, **When** the person switches the branch or closes the window, **Then** MG-4942 holds: nothing is written to a file, the switch is refused and closing asks first.
4. **Given** such a text, **When** the key is removed, **Then** the text is stored as before and the message goes.
5. **Given** a brief with key-like text typed before the song was open, **When** the song is opened and the text is put below the plan, **Then** the song's plan text has no key.
6. **Given** a read-only window with a typed plan text that holds a key, and another plan text in the song, **When** the person chooses Edit here, **Then** the typed text stays in the panel, which says that it is only there, and the song keeps the other one.
7. **Given** a plan text with a key, **When** an AI run is started from it, **Then** nothing starts and nothing is stored.
8. **Given** a plan file with a key in a remark, a title, a section or a track name, **When** it is imported or added to an album, **Then** it is refused, and no version is made.
9. **Given** an AI host that sends a plan text with a key over MCP, **When** it asks for a candidate, **Then** it is refused and no candidate is stored.

---

### User Story 2 - An old key leaves the song, my text stays (Priority: P1)

An earlier version stored a plan text or a brief with a key in the song. Only the key goes.

**Why this priority**: each checkpoint wrote it again.

**Independent Test**: store drafts as the earlier version did, open the song, run a checkpoint, compare.

**Acceptance Scenarios**:

1. **Given** a song whose draft of the plan text or brief holds a key, **When** it is opened for editing, **Then** the panels show the text with the mark where the key was, and the next checkpoint stores exactly that. Nothing else changes.
2. **Given** a stored brief that can't be read and holds a key, **When** the person writes a new one, **Then** the old one is kept in a file without the key (MG-4942).
3. **Given** a session on a branch whose draft holds a key, **When** the session is resumed, or saved and closed, **Then** the checkpoint that this writes has the draft without the key and otherwise unchanged.

---

### User Story 3 - My key doesn't land in a plan of the Plan editor (Priority: P2)

**Why this priority**: the Plan editor starts from the brief as typed, so a key in the brief goes along.

**Independent Test**: save a plan with a key in each of its fields and count what the song has stored.

**Acceptance Scenarios**:

1. **Given** a plan with key-like text in any of its fields, **When** it is saved or copied as an alternative, **Then** it is refused with the name of the field, and nothing is stored.
2. **Given** a plan of an earlier version with a key, **When** it is opened, **Then** all of its text is shown; **When** it is started, **Then** it is refused; **When** the key is removed and it is saved, **Then** it is stored.
3. **Given** a refused AI plan, **When** the person repairs it with a text that holds a key, **Then** the repair is refused, nothing is stored and nothing is sent.

### Edge Cases

- **What stays with a key**: versions of the song, saved plans and checkpoints that an earlier version has stored are the song's history and aren't rewritten; backups neither. Known limit; the person has to renew the key at the provider.
- A project file (.mgproj) or recovery journal of an earlier version with a key: imported as before, because it is the person's older work. The version then holds the key.
- A song opened read-only: the text is shown with the mark; nothing is stored.
- A song whose accepted plan has key-like text: it opens and plays as before. Compiling that plan again is refused until the text is removed.
- A plan from an AI model with key-like text: it can be proposed and is stored as a proposal; no version is made from it. A plan that is refused for another reason is kept for repair as before, with the key-like text in it. No paid
  request starts because of the key.
- A key with one of its own letters, or an invisible character in it, written as an escape isn't recognised. The program never writes one like that.
- A song that an AI host makes from a plan text only for its session (`workspace.create_song`): not refused. It is in memory only, no command brings it to the disk, and the log names tools and times, not texts. To get into the song the
  text must go through the candidate, which is refused.
- A key broken over two lines: a line break ends a key, as in the cleaning of requests, because joining the lines could take the person's next word. If fewer than 8 characters stand between "sk-ant-" and the break, the key is not
  recognised: it is stored, and the person isn't told. Otherwise a typed text is refused, and in an old draft the second line stays.
- Ordinary words that have the shape of a key, for example "task-ant-hillside12" or "SK-drum-groove-120bpm": refused in the same way, and in an old draft the mark takes their place.
- A key typed letter by letter: up to 7 characters behind "sk-ant-" can be stored, as in MG-4498.
- A recovery file or a file of a song without a folder from an earlier version isn't changed.
- Other drafts of the song (the view, the provider choice, the session's list of steps) hold no text field of the brief or plan; the rule isn't asked there.
- Texts that this feature doesn't cover: region instructions, AI requests of the menu, factory requests, reasons and notes. Research proposes a separate id.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song MUST refuse a draft of the plan text, of the brief or of an interrupted run that holds key-like text, whichever way it comes. The last draft without a key MUST stay, and all other drafts MUST be stored as before.
- **FR-002**: While the plan panel holds a text that the song refused, it MUST say so with the reason, without repeating the key; the message goes with the key.
- **FR-003**: A plan text with key-like text MUST NOT become a version, a candidate or an applied plan. The refusal comes before anything is written.
- **FR-004**: An AI run MUST NOT start from a plan text with key-like text.
- **FR-005**: A plan with key-like text in any field MUST NOT be saved, copied or started. The refusal MUST name the field and MUST NOT repeat the text.
- **FR-006**: A repaired AI plan with key-like text MUST be refused before it is stored.
- **FR-007**: When a stored draft of the plan text, the brief or an interrupted run holds key-like text, the program MUST show and use it with the mark in the key's place, and the next checkpoint MUST store that. Everything else MUST stay as it is; no draft is deleted.
- **FR-009**: No checkpoint MUST hold key-like text in the drafts of FR-001, whoever writes it; only the key gives way to the mark. Where the text comes from the command line, the program MUST refuse it instead.
- **FR-008**: The rule and the sentences MUST be those of MG-4498. No new sentence comes with this feature; one that says that an old key was taken out, and that older saved states can still hold it, waits for the owner.

### Key Entities

- **Drafts of a branch**: named texts that a checkpoint stores together; three of them are texts of the person.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With key-like text in the plan panel, 0 new drafts and 0 new versions of the song hold it after typing, Save draft, Apply, a checkpoint and Edit here.
- **SC-002**: With key-like text in each of the 10 text fields of a plan, 0 plans are stored, and 0 messages repeat the text.
- **SC-003**: From a stored draft with a key, 0 characters other than the key are lost, and the next checkpoint holds 0 keys, whether the window, a resumed session or a closed session writes it.
- **SC-004**: 100 % of texts without key-like text are stored as before, among them one with "SK-Bratislava".
- **SC-005**: From a plan file with a key, 0 versions are made; from a plan text with a key over MCP, 0 candidates; from a repaired AI plan with a key, 0 stored plans and 0 requests.

## Assumptions

- MG-4498 has the rule and its tests. MG-4942 has the files kept aside and the questions at a branch switch and at closing. All three join together.
- Only the person types into these fields; an AI proposal goes through its own checks.
- The program's requests to a provider have their own cleaning, which isn't changed.
