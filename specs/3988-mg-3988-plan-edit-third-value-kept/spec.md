# Feature Specification: A tempo, metre or key typed in the Plan editor is used

**Feature Branch**: `feat/mg-3985-saved-plan-approval`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-3988: where the brief and the AI plan differ in tempo, metre or key, a value in the reviewed plan that equals neither is used whatever the box says; keys are compared as keys; an unreadable key stops approval. Changing the field in the Plan editor to the plan's value ticks the box, to the brief's value unticks it; filling by the program changes no box; a saved plan opened again with the plan's value ticks it (ruling 361). The line before approval names each value. The record says editor_value. The key's box has its own name. The command line shares the rule."

## Clarifications

### Session 2026-12-26

No person was asked; each answer is a reversible lead decision.

- Q: Which key is used when the person empties the key field while brief and plan differ in key? → A: The box decides, as for an unchanged field; the line names the key. An empty field is no typed value.
- Q: Does a third value change the box? → A: No. The box stays as it is, the typed value is used, and the line says so.
- Q: Does showing a saved plan with the brief's value untick a box that the person ticked? → A: No. The form always starts with the brief's value, so it says nothing about the box.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A typed third value is used (Priority: P1)

The brief says 120 BPM, the AI's plan 100. The person types 110 in the Plan editor and approves. The song has 110 BPM. The same holds for metre and key.

**Why this priority**: Today the typed value is replaced by the brief's without a word, and paid requests start on it.

**Independent Test**: With a stand-in model whose plan differs from the brief in all three fields, type a third value in each field, approve, and read the approved plan, the song and the approval record.

**Acceptance Scenarios**:

1. **Given** brief 120 and plan 100, **When** the person types 110 and approves, **Then** the approved plan and the song have 110 BPM: 24 bars of 4/4 last 52.4 seconds, not 48.0.
2. **Given** brief 4/4 and plan 3/4, **When** the person sets 6/8 and approves, **Then** the approved plan and the song are in 6/8.
3. **Given** brief C major and plan A minor, **When** the person types F#m and approves, **Then** the approved plan and the song are in F# minor.
4. **Given** any of these with the field's box ticked, **When** the person approves, **Then** the typed value is still used.
5. **Given** brief C major and plan A minor, **When** the person types "H sharp-ish" and approves, **Then** approval stops, the status names the key field and the text, and nothing is stored, started or sent.
6. **Given** an approval with a typed value, **When** its record is read, **Then** it holds the brief's value, the plan's value, the used value and that it came from the Plan editor.

---

### User Story 2 - The box follows what the person types (Priority: P1)

The Plan editor shows the brief's 120. The person types 100, the value of the AI's plan. The box "Use the plan's tempo" becomes ticked, and the song has 100 BPM.

**Why this priority**: Otherwise the editor shows 100 and the song has 120.

**Independent Test**: Type the plan's value, then the brief's, then click the box, and read the box, the line and the approved plan.

**Acceptance Scenarios**:

1. **Given** an unticked box, **When** the person changes the field to the plan's value, **Then** the box is ticked and approval uses the plan's value.
2. **Given** a ticked box, **When** the person changes the field to the brief's value, **Then** the box is unticked and approval uses the brief's value.
3. **Given** scenario 1, **When** the person then unticks the box, **Then** the box decides, the brief's value is used and the line names it.
4. **Given** a plan in G minor and a brief in C major, **When** the person types Gm, **Then** this is the plan's key, not a third value, and the box is ticked.
5. **Given** the program fills the editor from the AI's plan, **Then** no box changes.
6. **Given** a plan that was saved with the plan's tempo, **When** the song is opened again and the saved plan is shown, or the person opens it from the list, **Then** the box is ticked and approval uses that tempo.

---

### User Story 3 - The line names each value before approval (Priority: P2)

Before the press the page says, for each field in which brief and plan differ, which value is used and whose it is.

**Why this priority**: The person sees the outcome before money is spent.

**Independent Test**: Read the line in each of the states above.

**Acceptance Scenarios**:

1. **Given** a typed tempo of 110, an unticked key box and a ticked metre box, **When** the review step is shown, **Then** the line names 110 as the person's own value, the brief's key and the plan's metre.
2. **Given** a typing or a click on a box, **Then** the line changes at once.
3. **Given** an unreadable key, **Then** the line says that approval will stop because of it.

---

### User Story 4 - The command line follows the same rule (Priority: P3)

`studio song create` decides these fields by the same rule and writes the same record.

**Why this priority**: Two rules would give two songs for one plan.

**Independent Test**: Run the existing check of `--accept-plan-value` unchanged, and the shared rule with a third value.

**Acceptance Scenarios**:

1. **Given** the brief's or the plan's value, **When** the command runs with or without `--accept-plan-value`, **Then** its result and record are the same as before.
2. **Given** a record from an earlier version, **When** it is read, **Then** it reads as before.

### Edge Cases

- The key field is emptied while the keys differ: an empty field is no value, so the box decides and the line names the key.
- The person types a third value and later goes back to the brief's or the plan's: the box follows the last value.
- While a value is being typed the field may pass through the plan's or the brief's value ("G" on the way to "Gm"): the last value counts.
- F# minor and Gb minor are the same key; E minor and E dorian are not.
- The AI plan's value can't be used (for example 999 BPM): a typed value is used; otherwise the brief's stays and the record says that the plan's value was not valid, as before.
- Compose with AI again while the plan is in review: the boxes start unticked, as before; a field that holds the plan's value ticks its box again.
- Another plan in the editor: no box changes, approval stops (MG-3985).
- A field in which brief and plan agree has no box; what the editor shows is used, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For tempo, metre and key, where the brief and the AI plan differ, a value in the reviewed plan that equals neither MUST be used in the approved plan and the song, whatever the box says.
- **FR-002**: Where the reviewed value equals the brief's or the plan's value, the box MUST decide: ticked uses the plan's, unticked the brief's.
- **FR-003**: Keys MUST be compared as keys (root and mode), however they are written: `Gm`, `G minor` and `g minor` are one key.
- **FR-004**: A key that can't be read MUST stop the approval with the name of the field, also where brief and plan differ in key; nothing is stored, started or sent.
- **FR-005**: When the person changes a field to the plan's value, its box MUST become ticked; to the brief's value, unticked. A later click on the box MUST decide again.
- **FR-006**: Filling the editor by the program MUST NOT change a box, with one exception: a saved plan of the AI plan in review that is shown again and holds the plan's value MUST tick the box. It MUST NOT untick one.
- **FR-007**: The line before approval MUST name each of these fields with the value that approval uses and its source, in place of the sentence of MG-3985 FR-009:

  | Source | Text of the field |
  |---|---|
  | typed | `<field> <value> (yours, from the Plan editor)` |
  | plan | `<field> <value> (the AI plan's)` |
  | brief | `<field> <value> (the brief's)` |
  | unreadable key | `key "<text>" can't be read, so approval will stop` |

  The fields follow `Where brief and plan differ: `, are separated by semicolons and end with a full stop.
- **FR-008**: The status after approval MUST name a typed value as `<field> <value>: your value from the Plan editor.` The two texts for the plan's and the brief's value stay.
- **FR-009**: The approval record MUST say `editor_value` with the source `plan_editor` and the used value for a typed value. Entries for the other two cases MUST keep their bytes. Records without the used value MUST read as before.
- **FR-010**: `studio song create` MUST use the same rule. Its results for the brief's and the plan's values MUST stay as they are.
- **FR-011**: The three boxes MUST have different object names; the key's is `planValueChoice_key`.
- **FR-012**: The user guide MUST describe the rule for all three fields, the boxes and the emptied key field.

### Key Entities

- **Differing field**: tempo, metre or key with the brief's value and the AI plan's value, stored with the plan.
- **Decision**: which value of a differing field was used and why; new: a third outcome with the typed value.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 3 of 3 fields a typed third value is in the approved plan, the song and the record, with the box ticked and unticked.
- **SC-002**: In 100% of the tested states the line before approval names the value that the approved plan then has.
- **SC-003**: An unreadable key gives 0 new records, 0 sessions and 0 requests.
- **SC-004**: The existing tests of the boxes and of the command line pass unchanged.

## Assumptions

- MG-3985 is in: approval reads the editor's content, and the line before approval exists.
- The Brief tab has no key field, so in the window brief and plan can differ in key only when the plan was asked for with a key on the command line (`studio song create --key`) and is then opened in the window.
- MG-3986 is in: the key reader and its refusal text exist.
- On the command line the reviewed plan always carries the brief's values, so a third value can't arise there today. The rule is shared, so that it holds if that changes.
- The wording is a default for the owner. No consent or privacy text changes, and nothing is sent by this change.
