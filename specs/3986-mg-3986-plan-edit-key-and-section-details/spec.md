# Feature Specification: A plan edit of the key or a section name is used in full, or refused with a reason

**Feature Branch**: `feat/mg-3986-plan-edit-key-sections`

**Created**: 2026-12-23

**Status**: Draft

**Input**: ledger row MG-3986: "a plan edit of the key or a section name is used in full or refused with a reason."

Before generating, a person can edit the plan: the key, the names of the sections, their length and their order. Two of these edits are
lost today without a word. A key such as `F#m` or `E` is ignored, and the song comes in the plan's old key. A renamed section loses its type,
its energy and its harmony, because they are looked up by the name. The same happens on the command line with the key of a brief file.

## Clarifications

### Session 2026-12-23

Answered by the author, because no user was available; each can be changed later.

- Q: Does the key `E` in the key field mean E major, or E in the plan's mode? → A: E major, as the ledger asks. The plan shows the key it will use.
- Q: Is a section name that a plan can't have changed for the person, or refused? → A: Refused, with a name that works. The person sees which
  name the song will have.
- Q: A row gets the name of a section that was removed before. Is that the old section or a new one? → A: The old section with its details. That
  is what happens today, and it lets a person undo a removal.
- Q: Two names were exchanged. Do the details follow the name or the row? → A: The row. The person renamed two sections and didn't move them.
- Q: Does a brief file with a list of sections follow the same rules? → A: Yes. Its sections have no note of where they came from, so a section
  with the name of one in the plan takes its details, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The key that I type is the key of the song (Priority: P1)

The person types a key into the plan's key field, in the way musicians write it, and approves the plan.

**Why this priority**: a song in the wrong key is wrong from the first note, and nothing says so.

**Independent Test**: take one stored plan, set the key field to each text in the scenarios and read the key of the generated plan.

**Acceptance Scenarios**:

1. **Given** a plan in D minor, **When** the key field says `F#m`, **Then** the generated plan's key is F# minor.
2. **Given** the same plan, **When** it says `F# minor`, **Then** the key is F# minor.
3. **Given** the same plan, **When** it says `E`, **Then** the key is E major.
4. **Given** the same plan, **When** it says `H sharp-ish`, **Then** the plan isn't approved, nothing is generated or stored, and the message
   names the key field, repeats the text and gives an example that works.
5. **Given** the same plan, **When** the field is empty or still says `D minor`, **Then** the generated plan has the same bytes as before
   this change.

---

### User Story 2 - A renamed section stays the same section (Priority: P1)

The person renames `verse` to `story` and leaves the rest as it is.

**Why this priority**: the renamed section today loses what the AI planned for it, or the whole plan is refused because a track still
names the old section.

**Independent Test**: rename one section of a stored plan and compare the generated plan with the one before the rename.

**Acceptance Scenarios**:

1. **Given** a section with a type, an energy and a harmony, **When** it is renamed, **Then** the generated plan has the same type, energy
   and harmony under the new name.
2. **Given** a track that plays only in that section, or has its own settings there, **When** the section is renamed, **Then** the track
   names the new name, and its settings are the same.
3. **Given** a renamed section in an approved plan, **When** the song is closed and opened again, **Then** the plan is generated with the
   same bytes.
4. **Given** a renamed section whose length was changed too, **Then** the new length is used and the other details stay.

---

### User Story 3 - No section gets another section's details without a word (Priority: P1)

The person renames, moves, adds and removes sections in one go.

**Why this priority**: with several edits at once a lookup by name or by position gives a section the details of another one, and the
person can't see it.

**Independent Test**: for each row of the result table (FR-008) make the edit and compare the details of each section.

**Acceptance Scenarios**:

1. **Given** sections A, B and C, **When** B is renamed to X and moved to the front, **Then** X has B's details, and A and C have their own.
2. **Given** sections A and B, **When** the two names are exchanged, **Then** the details go with the row: the row that was A and is now
   called B has A's details.
3. **Given** two rows with the same name, **When** the plan is approved, **Then** it is refused, and the message has the name and the numbers of
   both rows. Nothing is generated.
4. **Given** an added row, **Then** its section has only its name and its length. It takes no details from another section.
5. **Given** A was renamed to X, **When** a new row called A is added, **Then** X has A's old details, and the new A has only its name and
   length.

---

### User Story 4 - The key of a brief file is used or refused (Priority: P2)

A person starts `studio song create` with a brief file that has a key.

**Why this priority**: the same fault on the command line; it concerns fewer people.

**Independent Test**: run the command with made-up brief files and the built-in planner and read the key of the generated plan.

**Acceptance Scenarios**:

1. **Given** a brief file with the key `E`, **When** the song is made, **Then** the generated plan is in E major, not in C major.
2. **Given** the key `F#m`, **Then** it is in F# minor.
3. **Given** the key `H sharp-ish`, **Then** the command stops before any plan is asked for or stored. The message names the field
   `key.value`, repeats the text and gives an example such as `F#m`.
4. **Given** the key `D minor`, **Then** the generated plan has the same bytes as before this change.

---

### Edge Cases

- Other ways of writing a key: `e minor`, `Bb major`, `B-flat`, `D:minor`, `D_MINOR` and `E minor pentatonic` are read. A lone small `e` is E
  major, because no mode was given; `em` is E minor.
- More than a key in the field, such as `E and dark` or `D minor then F major`: refused. Half of a text is never used.
- An unknown mode, such as `E happy`: refused with the same message.
- The key of the brief is written another way than in the plan, such as `F#m` for F# minor, or `Gb` for F# major: it is the same key. The
  report on brief and plan says "kept" and there is no note "Brief and plan differ" for it. (On main `F#m` in a brief file was refused, so
  the wrong note came with this feature; `E` had it before.)
- A plan was approved before this change with a key that was ignored then, such as `E`: when the song is opened, the plan is shown in E major,
  because that is what its key field says. If the text can't be read, the reason is shown. Music that was made from it doesn't change.
- A section name with a space or another character that a plan can't have, such as `my verse`: refused with the row number and a name that
  works (`my_verse`). A name can have the letters a to z and A to Z, digits and `_`; it can't start with a digit, and it has at most 64 characters.
- The AI's plan has the sections `Verse` and `VERSE`, and a third row gets the name `VERSE`: refused with the name and the numbers of the
  two rows called `VERSE`. A row is compared with every row before it.
- A row without a name: refused with the row number.
- A brief file has two sections with the same name: the plan's own sections are kept as before, and the warning gives this reason.
- The button for a new row suggests a name that is allowed and not yet used.
- A removed section that a track still names: the plan is refused as before; no track is changed behind the person's back.
- Two rows that come from the same section, which only a stored plan made elsewhere can have: the first keeps the details, the second counts as added.
- A plan that was stored before this change has no note of where a section came from: it is generated as before, by name.
- An older version of the program that opens a song with a renamed section shows that plan as damaged and changes nothing. Plans without a
  rename open there as before.
- The approved plan's text can't be made when the song is opened: the reason is shown. Today the window shows nothing.

## Requirements *(mandatory)*

### Functional Requirements

**Key**

- **FR-001**: The key field MUST accept a key in every way that the program already reads in a prompt, and a tonic with any mode that a
  plan can have. The whole text MUST be read.
- **FR-002**: A tonic without a mode MUST mean major.
- **FR-003**: A text that isn't empty and can't be read in full as one key MUST be refused before anything is generated or stored. The
  message MUST name the field, repeat the text and give the examples `F#m`, `F# minor` and `E`.
- **FR-004**: An empty key field MUST keep the plan's key.
- **FR-005**: The key of a brief file MUST follow FR-001 to FR-003. It MUST be read before a plan is asked for, and the message MUST name
  `key.value`. An empty or blank `key.value` is refused in the same way; a brief that leaves the key open leaves the field out.
- **FR-014**: The report on brief and plan MUST compare keys as they are read, not as they are written. It MUST show the person's own text.

**Sections**

- **FR-006**: A renamed section MUST keep its type, energy, harmony and every other detail except its name and length. Tracks that name it, in
  their list of sections or in their settings for one section, MUST name the new name. Several renames MUST be done together, so that
  exchanged names come out right.
- **FR-007**: The program MUST know which section of the AI's plan a row came from. It MUST keep this through renaming, moving, saving and
  opening. It MUST NOT guess it from the row's position.
- **FR-008**: The result of each edit MUST be the one in this table, and the guide MUST show the table to people.

  | Edit | Result |
  |---|---|
  | renamed, moved, or both | the row keeps its section's details |
  | names of two sections exchanged | the details go with the row, not with the name |
  | added row with a new name | name and length only |
  | added row with the name of a section that is in no other row (removed before) | that section again, with its details |
  | added row with the old name of a renamed section | name and length only |
  | two rows with the same name; capitals don't matter, except between two names that the AI's plan has itself | refused, with the name and both row numbers |
  | row without a name, or with a name a plan can't have | refused, with the row number and, if possible, a name that works |
  | removed row whose section a track names | refused as before, also if another section was renamed to its name |

- **FR-009**: The panel MUST suggest an allowed, unused name for a new row.

**What stays**

- **FR-010**: The generated text of a plan without edits, and of a plan with an edit that was used correctly before, MUST keep its exact bytes.
  Used correctly before are: a key with a note, a space and a mode of the program; a changed length, order, tempo or metre; an added section.
- **FR-011**: A stored plan without a renamed section MUST keep its exact bytes, so older versions can open it.
- **FR-012**: If the text of an approved plan can't be made when it is shown again, the window MUST show the reason.
- **FR-013**: The guide and the description of the brief file MUST say which key texts are read.

### Key Entities

- **Row of the plan editor**: name, length and, if it was renamed, the name of the section in the AI's plan it came from.
- **Generated plan**: the plan's text from which the song is made. It has the edits; the AI's own plan stays stored unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every key text in the scenarios and edge cases gives either the key it names or a refusal; none gives another key.
- **SC-002**: For every row of the table in FR-008, the result is the documented one, and no section has details of another section.
- **SC-003**: All example plans of the program that aren't edited give the same bytes as before this change.
- **SC-004**: After each refusal, no plan, song or task was stored, and no AI was asked.

### Acceptance of the ledger

| Ledger | Covered by | Planted fault that the test has to find |
|---|---|---|
| AC-1 key (`ai.plan_edit_key`) | US1 | the unreadable key is ignored |
| AC-2 renamed section (`ai.plan_edit_section`) | US2 | details are looked up by the name only |
| AC-3 several edits | US3 | after a move, details are taken by position |
| AC-4 same bytes | US1 5, FR-010, SC-003 | the order of fields changes |
| AC-5 key of a brief file (`ai.brief_key_text`) | US4, FR-014 | a key is read only if it has a space; the report compares the texts |

## Assumptions

- How a key in a prompt is read doesn't change. The key field uses the same reading.
- The strict reader that measures how well a song follows its brief isn't changed. It gets the key in the form it knows.
- The text that is sent to an AI doesn't change.
- Keeping other edits of the plan editor (MG-3985), building after this feature (MG-3987) and MG-3988 are separate features.
- Reading and refusing happen on this computer. Nothing here contacts an AI, sends a request again or changes the AI that was chosen.
- Tests use made-up plans and the built-in planner. No test contacts an AI.
- The window gets no new control, so its keyboard use and its names for screen readers stay as they are.
