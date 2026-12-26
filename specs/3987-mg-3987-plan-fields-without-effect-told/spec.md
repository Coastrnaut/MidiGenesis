# Feature Specification: Changes in the Plan editor that this song will not use are named

**Feature Branch**: `feat/mg-3985-saved-plan-approval`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-3987: fields of the Plan editor that don't change the song made from the AI plan in review are named before approval when the person changed them (prompt, genre, mood, target duration, instruments, constraints, each box of Work to plan). Changed means different from what the editor returned right after it was filled from this AI plan; the same after a restart. The sentence stands beside MG-3985's line and follows each edit; none for another plan. A test walks every key of the stored form."

## Clarifications

### Session 2026-12-26

No person was asked; each answer is a reversible lead decision.

- Q: Is the sentence part of the line that says which plan Approve uses, or its own line under it? → A: Its own line directly under it, with its own name for a screen reader, so that each can be read alone.
- Q: In which order are the fields named? → A: In the order of the form, so the person finds them from top to bottom.
- Q: How are boxes of Work to plan named? → A: One entry "Work to plan" with the changed boxes in brackets, for ticked and unticked boxes alike.
- Q: Is a change named when the person makes it and the brief happens to say the same? → A: Yes. The AI's plan was made without it, so this song will not have it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A change without effect is told before the press (Priority: P1)

The AI's plan is for piano and bass. In the Plan editor the person adds "strings" and sets the target duration to 180 seconds. The song would still have two tracks and its own length. The page says so before the person presses Approve.

**Why this priority**: Approval starts paid requests. Without the sentence the person pays for a song that lacks the change, and nothing says why.

**Independent Test**: With a stand-in model, change each field without effect through the window, and read the page before the press.

**Acceptance Scenarios**:

1. **Given** the AI's plan in review, **When** the person adds "strings" to the instruments and sets the target duration to 180, **Then** the page says before the press: "These changes will not change this song: Target duration, Instruments. To have them used, change the brief and ask for a new plan."
2. **Given** the same, **When** the person changes the prompt, the genre, the mood or the constraints, **Then** the sentence names that field.
3. **Given** the same, **When** the person unticks "bass" in Work to plan, **Then** the sentence names "Work to plan (bass)".
4. **Given** the sentence is shown, **When** the person puts the field back, **Then** it no longer names the field; with no field left it is gone.
5. **Given** the sentence is shown, **When** the person presses Approve, **Then** the approval goes on without a question, and the approved plan holds the fields as typed.

---

### User Story 2 - No false alarm (Priority: P1)

A person who changed nothing, or only what the song uses, sees no sentence.

**Why this priority**: A warning that is wrong once is not read again.

**Independent Test**: Open plans whose values the editor shows in another form (24 layers, an instrument with a comma), change only fields that act, and read the page.

**Acceptance Scenarios**:

1. **Given** an AI plan with 24 layers and the instrument "bass, fretless", **When** the person changes nothing, **Then** there is no sentence.
2. **Given** an AI plan, **When** the person changes the name, the key, the tempo, the metre, or the name, bars or order of a section, **Then** there is no sentence.
3. **Given** another plan in the Plan editor, **Then** there is no sentence; the page says why approval stops (MG-3985).

---

### User Story 3 - The same after a restart (Priority: P2)

The person saves the changed plan, closes the program and opens the song again. The saved plan is back in the editor, and the page names the same fields.

**Why this priority**: Otherwise saving would hide the sentence.

**Independent Test**: Save with a changed instrument list, open the song folder in a new window, and read the page.

**Acceptance Scenarios**:

1. **Given** a plan saved with changed instruments, **When** the person has just saved it, **Then** the sentence still names Instruments.
2. **Given** the same, **When** the song is opened again and the plan is in review, **Then** the sentence names Instruments.
3. **Given** the same, **When** the person opens the saved plan from the list, **Then** the sentence names Instruments.

---

### User Story 4 - A new field can't be forgotten (Priority: P2)

A developer adds a field to the plan. Either it changes the song or it is in the list of fields without effect; otherwise a test fails.

**Why this priority**: The list would go stale without a word.

**Independent Test**: Walk the keys of the stored plan, change one at a time and compare the plan text that the song is made from.

**Acceptance Scenarios**:

1. **Given** a plan in which every field has a value that is not its default, **When** each key of its stored form is changed alone, **Then** the plan text changes or the key is in the list of fields without effect, never both.
2. **Given** a stored key that the test does not know, **Then** the test fails and names it.

### Edge Cases

- Spaces at the end of a text field, or a different spacing in the instrument list: the editor reads the same value, so nothing changed.
- Work to plan with several changed boxes: one entry, "Work to plan (bass, rhythm)".
- The changed field now says what the brief says: it is still named, because the AI's plan was made without it.
- The person makes a new song plan (a new AI plan comes into review): the comparison starts again with the new plan.
- A rejected, started or unreadable saved plan: no sentence, because approval stops.
- A plan without an AI behind it (offline plan in review): the same rule, since it is made into a song in the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Fields of the Plan editor without effect on the song MUST be: prompt, genre, mood, target duration, instruments, constraints and each box of Work to plan. Fields that act are: name, key, tempo, metre, and the names, bars and order of the sections. Layers and tuning come from the AI's plan and have no field in the editor.
- **FR-002**: While a plan of the AI is in review and approval would use what the editor shows, the page MUST name each field without effect that the person changed, before the press.
- **FR-003**: A field MUST count as changed when what the editor returns differs from what the editor returned right after it was filled from this AI plan. The stored proposal itself MUST NOT be the measure.
- **FR-004**: A saved plan MUST be compared in the same way with the AI plan that it came from: after Save, after a restart, and when it is opened from the list.
- **FR-005**: The sentence MUST be: `These changes will not change this song: <fields>. To have them used, change the brief and ask for a new plan.` The fields have the names of the form, in the order of the form, separated by commas; changed boxes are named in brackets behind `Work to plan`.
- **FR-006**: The sentence MUST stand directly under the line that says which plan Approve uses (MG-3985), be readable by a screen reader under its own name, and follow each edit at once.
- **FR-007**: With no such change, with another plan in the editor, and outside the review step there MUST be no sentence.
- **FR-008**: The sentence MUST NOT stop the approval or ask a question, and nothing about what is approved, stored or sent changes.
- **FR-009**: An automatic check MUST walk every key of the stored form of a plan whose fields all have a value that is not the default, and MUST fail for a key that neither changes the plan text of the song nor is listed as without effect, for a listed key that does change it, and for an unknown key.
- **FR-010**: The user guide MUST say which fields act and what to do to have the others used.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the six fields and eight boxes without effect is named within the same moment as the edit, 14 of 14.
- **SC-002**: No sentence for an untouched plan and for each of the acting fields, 0 false alarms.
- **SC-003**: The same fields are named before saving, after saving and after a restart.
- **SC-004**: Leaving any one field out of the list turns a check red.

## Assumptions

- MG-3985 (which plan Approve uses), MG-3986 (key and section edits) and MG-3988 (tempo, metre and key where brief and plan differ) come first; without MG-3988 tempo, metre and key would not always act.
- The changed fields stay in the approved plan's record as today. No request to a role was found that reads them (reading of 2026-12-25); making them act is not part of this feature.
- The box in Work to plan changes which tasks the approved session lists, not the notes; the sentence speaks of the song only.
- The command line has no Plan editor, so it needs no sentence.
- The wording is a default for the owner to confirm.
