# Feature Specification: Approving an AI plan keeps the edits that the person saved

**Feature Branch**: `feat/mg-3985-saved-plan-approval`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-3985: after Save the Plan editor's plan is no longer handed to approval; the AI's own plan is used without a message and up to 32 paid requests start. Approval uses what the Plan editor shows when it comes from the AI plan in review, saved or not. A saved plan stores the AI plan's id (ruling 361), so the edits also survive a restart. If the saved plan and the AI plan can't be matched, approval stops and says why; it never falls back silently."

## Clarifications

### Session 2026-12-25

No person was asked; each answer is a reversible lead decision.

- Q: Does approval stop, or use the AI's plan as it came, when the editor holds another plan? → A: It stops. Ruling 361 says that approval never falls back silently, and the person would otherwise pay for a plan that isn't on the screen.
- Q: Does Compose with AI replace another plan in the editor that wasn't saved? → A: Yes, as before this feature. It is the way back that the reason names, so the person chooses it.
- Q: What does the editor show after a restart when the newest saved plan of this AI plan is rejected or can't be read? → A: The rejected plan is opened and the unreadable one is named; approval stops until the person saves it again or chooses Edit plan. An older saved plan is never taken instead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Saved edits are in the song (Priority: P1)

A person asks the AI for a plan, makes a section longer in the Plan editor, saves the plan and approves it. The song is made from the plan with the longer section.

**Why this priority**: Today the edit is dropped without a word and paid requests start on a plan that the person didn't approve.

**Independent Test**: Ask a stand-in model for a plan, change one section to 12 bars, press Save, press Approve plan and generate, and read the approved plan and the generated song.

**Acceptance Scenarios**:

1. **Given** an AI plan in review and a section changed to 12 bars and saved, **When** the person approves, **Then** the approved plan and the song have 12 bars in that section.
2. **Given** a saved edit and a second change after Save that isn't saved, **When** the person approves, **Then** the plan is used as the editor shows it, with both changes.
3. **Given** an AI plan with changes that were never saved, **When** the person approves, **Then** the changes are used, as before this feature.
4. **Given** an AI plan that the person didn't touch, **When** the person approves, **Then** the approved plan equals the AI's plan, as before this feature.
5. **Given** an alternative that the person made from the saved plan and that the editor shows, **When** the person approves, **Then** the alternative is used.

---

### User Story 2 - Another plan is never taken, and never silently replaced (Priority: P1)

While an AI plan waits for approval, the person opens another plan in the Plan editor. The page says at once that the two don't belong together. Approval stops with the reason and the way back.

**Why this priority**: Approval starts paid requests. Neither the unrelated plan nor the AI's own plan is what the person sees as "the plan" at that moment.

**Independent Test**: With an AI plan in review, open another saved plan or press New plan, read the line on the Compose with AI page, press Approve and count requests and stored records.

**Acceptance Scenarios**:

1. **Given** an AI plan in review, **When** the person opens a saved plan that wasn't made from it, **Then** the line before approval names that plan and says that approval isn't possible, and why.
2. **Given** that state, **When** the person approves, **Then** nothing is approved, stored, started or sent, and the status names the reason and the way back.
3. **Given** the same after New plan, or after a plan was opened from the brief, **Then** the same holds.
4. **Given** that state, **When** the person chooses Compose with AI again, **Then** the editor shows the AI plan again, with the edits that were saved for it, and approval works.
5. **Given** a saved edit that the person rejected, that already started a session, or that can't be read any more, **When** the person approves, **Then** approval stops and names which of these it is.
6. **Given** scenario 5, **When** the person chooses Edit plan on the plan card, **Then** the editor opens the AI's own plan and approval works with it.

---

### User Story 3 - Edits survive a restart (Priority: P1)

The person saves the edited plan, closes the program and comes back the next day. The edited plan is open for review, and approval uses it.

**Why this priority**: Ruling 361. Otherwise a restart would bring the silent loss back.

**Independent Test**: Save an edited AI plan, close the window, open the same song in a new window, choose Compose with AI, read the editor and the line, and approve.

**Acceptance Scenarios**:

1. **Given** an edited and saved AI plan, **When** the song is opened again and the person chooses Compose with AI, **Then** the editor shows the saved edit, the line names the saved plan, and approval uses it.
2. **Given** two plans that were saved for the same AI plan, **When** the song is opened again, **Then** the one that was saved last is shown, and the line names it.
3. **Given** a saved plan from a version without this feature, **When** it is opened beside the AI plan, **Then** it counts as another plan (User Story 2).
4. **Given** edits that were never saved, **When** the song is opened again, **Then** the AI's plan is shown as it came and the line says so.

---

### User Story 4 - The page says which plan is used (Priority: P2)

Before the person presses Approve, a line tells which plan it uses.

**Why this priority**: It turns the rule into something the person can see before money is spent.

**Independent Test**: Read the line in each state of the editor.

**Acceptance Scenarios**:

1. **Given** each state in FR-008, **When** the review step is shown or the editor changes, **Then** the line has the text of that state.
2. **Given** a brief and an AI plan that differ in tempo, metre or key, **When** the review step is shown, **Then** the line adds that the boxes decide these values.
3. **Given** choosing Compose with AI again while the editor holds the AI plan with unsaved changes, **Then** the changes are still there.

### Edge Cases

- Compose with AI while the editor holds another, unsaved plan: the AI plan's content replaces it, as before.
- The newest saved plan of this AI plan is rejected, started or unreadable at a restart: an older saved plan is not used instead; FR-005 applies.
- Save fails (for example a plan name that is too long): nothing is stored, the content stays and still belongs to the AI plan.
- The person asks for a new plan: the editor shows the new plan. A plan that was saved for the earlier AI plan is another plan.
- The plan history can't be read: the editor names it, approval stops with that reason, and Edit plan opens the AI's own plan.
- The plan card shows a preview from the brief or the stored plan of the song: Edit plan opens what the card shows, as before, and that is another plan.
- The composer's panels are made again while a plan is in review: the editor is filled as after a restart.
- The plan editor can't be shown at all: approval uses the AI's plan as it came, and the line says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Approval MUST use the content of the Plan editor, saved or not, when it comes from the AI plan in review.
- **FR-002**: A plan that is first saved from an AI plan's content MUST store the AI plan's id. An alternative MUST take over the id of its source. Records of other plans MUST keep their bytes, and records without an id MUST read as before.
- **FR-003**: Opening a saved plan MUST bring back its AI plan's id.
- **FR-004**: Content MUST count as another plan after New plan, after opening a plan with no id or another id, and after a plan was filled from the brief, from a new song's brief or from a plan card that doesn't show the AI plan in review.
- **FR-005**: When the editor holds another plan, or a saved plan of this AI plan that is rejected, started or unreadable, approval MUST stop before anything is stored, started or sent, and MUST name the plan, the reason and a way on.
- **FR-006**: When the review step is opened, also after a restart, the editor MUST stay as it is if it holds a usable plan of the AI plan in review. Otherwise it MUST show the plan that was saved last for that AI plan, or the AI's plan if none was saved.
- **FR-007**: Edit plan on a card that shows the AI plan in review MUST show the editor as it is if it holds a usable plan of it, and otherwise open the AI's own stored plan, never one rebuilt from the card.
- **FR-008**: In the review step a line MUST say which plan approval uses, and MUST follow each change in the editor:

  | Editor | Line |
  |---|---|
  | the AI's plan, unchanged | `Approve uses the AI's plan as it came.` |
  | the AI's plan with unsaved changes | `Approve uses the AI's plan with your changes in the Plan editor. They are not saved.` |
  | a saved plan of it | `Approve uses your saved plan "<name>", made from this AI plan.` |
  | the same with later changes | `Approve uses your saved plan "<name>", made from this AI plan, with your later changes. They are not saved.` |
  | another or unusable plan | `Approve is not possible yet: <reason and way on>` |

- **FR-009**: When the brief and the AI plan differ in tempo, metre or key, the line MUST add `The boxes below decide: <fields>.` The rule for these fields is unchanged here (MG-3988 changes it).
- **FR-010**: The reasons of FR-005 MUST be:

  | Case | Text |
  |---|---|
  | another plan | `the Plan editor holds "<name>", which was not made from the AI plan in review. Choose File > Compose with AI to bring the AI's plan back.` |
  | rejected | `you rejected "<name>". Save it again to use it, or choose Edit plan in the Plan card for the AI's own plan.` |
  | started | `"<name>" already started a session. Choose Edit plan in the Plan card for the AI's own plan.` |
  | unreadable | `your saved plan of this AI plan can't be read (<reason>). Choose Edit plan in the Plan card for the AI's own plan.` |

- **FR-011**: The status after a stopped approval MUST be `Not approved: <text of FR-010> Nothing was started or sent.`
- **FR-012**: The user guide MUST say which plan approval uses, and what happens with another plan.
- **FR-013**: The approval MUST keep the roles that the person chose, and the genre and length that the lead composer is told when it was chosen. Start generation
  MUST use them, also after a restart, and the page MUST show them beside it. They can't be changed there.
- **FR-014**: When the approval doesn't name the roles (an earlier version, or the command line), the page MUST show the role boxes beside Start generation, MUST
  say that the approval names none, and MUST ask with the names of the ticked roles before the start. When the lead composer is ticked, the question MUST also say
  that its genre and length come from the Brief tab, and name both. Without a yes nothing is started or sent.
- **FR-015**: `studio song create --resume` MUST make the song from the approved plan, never from its own values. `--accept-plan-value` with other values MUST be
  refused. When the approval names roles, the command MUST say that it runs none.

### Key Entities

- **AI plan in review**: the newest stored answer to a plan request, with its own id, that isn't approved yet.
- **Saved plan**: a plan in the Plan editor's list with its revisions; new: the id of the AI plan it was made from, if any.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all five states of User Story 1 the approved plan equals what the editor showed at the press.
- **SC-002**: With another plan in the editor, 0 requests are sent and 0 records are stored by a press of Approve.
- **SC-003**: After a restart, 100% of the saved edits of the AI plan in review are in the editor and in the approved plan.
- **SC-004**: The person can read which plan is used before the press in every state of FR-008.
- **SC-005**: Plans and songs that don't use this feature keep the same stored bytes.

## Assumptions

- The rule for tempo, metre and key stays as it is until MG-3988: the boxes decide.
- The number of layers and the tuning still come from the AI's plan, because the editor has no field for them.
- The command line approves a plan from a file that the person names, so it has no editor content to lose; it isn't changed.
- The wording is a default and is listed for the owner.
- Ruling 361 replaces the older sentence that a restart uses the AI's plan as it came.
- "Saved last" goes by the time of the newest saved revision.
