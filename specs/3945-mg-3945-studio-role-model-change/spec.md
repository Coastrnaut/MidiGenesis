# Feature Specification: The revision panel announces a role's model change before it sends

**Feature Branch**: `feat/mg-3940-3946-studio-parts`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-3945 Studio: a role model change is announced before the next send (MG-2515 split from
passed core work df571c84cd). AC-1: a role model change shows the announcement before the next send of that role |
AC-2: the announcement names the role, the old and the new model | AC-3: no send happens until it is shown; offscreen
test."

## Clarifications

### Session 2026-12-22

Autonomous run (lead's standing rule: recommended option taken, recorded here, reversible).

- Q: What does the panel show when the candidate's proposal detail cannot be read (no record of what made it)? → A: No
  line and no gate: the core gives no comparison then, and the panel never guesses one; the send behaves as before.
- Q: Which side counts as "the request" for a new request: the panel's fields or the saved request? → A: The saved
  request (the one about to be dispatched), so a new request and a resend follow one rule; for a new request it equals
  the panel's fields at the moment it is saved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the change before the request goes out (Priority: P1)

A role (for example the bass role) made a candidate with one provider profile and model. The person now asks for a
revision of that candidate in words, and the request would go to another profile, another model, or a scripted mock
instead of a real model (or the other way round). MG-2515 words that difference in the core: "Model change for <role>:
this proposal was made by <profile> (<model>); this request goes to <profile> (<model>)." The revision request panel
shows this line in its own labelled area above the payload preview, so the switch is never silent.

**Why this priority**: the wording exists in the core only; in the studio a request can go to another model without a
word.

**Independent Test**: A candidate made by one profile and model, a request set to another model: the panel's change area
reads exactly the core's line; with the same profile, model and mock flag, or the offline route, the area is empty.

**Acceptance Scenarios**:

1. **Given** a candidate made by role R with profile P and model A, **When** the person sets the request to profile P and
   model B and the preview refreshes, **Then** the change area reads the core's line for R, "P (A)" and "P (B)".
2. **Given** the same candidate, **When** the request uses profile P, model A and the same mock flag, **Then** the change
   area is empty.
3. **Given** the offline route (a typed edit), **When** the preview refreshes, **Then** the change area is empty.

---

### User Story 2 - Nothing is sent until the change was on screen (Priority: P1)

The person may change the profile or model and press send without the preview having refreshed. A send whose change
line was not on screen just before is refused once: the line is shown, the status says why, and nothing is sent. The
next send of the same request goes on (with consent, as before). This holds for a new request and for a resend.

**Independent Test**: With a scripted sender that counts calls, the first send after a model change sends nothing and
shows the line; the second send calls the sender once.

**Acceptance Scenarios**:

1. **Given** a change line that is not on screen, **When** the person sends, **Then** nothing is sent, the change area
   shows the line, and the status reads "Not sent yet: the model for role <R> changed. Check the line above, then send
   again."
2. **Given** that the line is on screen, **When** the person sends again, **Then** the request goes on exactly as before
   this feature (consent, dispatch record, one send).
3. **Given** a saved request whose profile or model differs from the panel's current settings, **When** the person
   resends it, **Then** the line for that saved request is the one that must be on screen first.

### Edge Cases

- A candidate whose proposal records no model: the core words it "(no model recorded)"; the panel shows it as it is.
- A request refused before sending for another reason (no sender, no consent, busy): the change gate adds nothing to
  that refusal and counts as no send.
- A candidate whose proposal detail cannot be read: no line and no gate; the send behaves as before.
- The line names profiles and models only: no request text, key or reply is in it.
- The change area is text, not colour, and is read by assistive technology.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The revision request panel MUST show a named, word-wrapped change area ("Role model change") above the
  payload preview. Whenever the preview refreshes for the provider route, the area MUST hold the core's change line for
  the selected candidate's role, the profile, model and mock flag that made the candidate, and the request's profile,
  model and mock flag; with no difference, or on the offline route, or with no candidate, the area MUST be empty.
- **FR-002**: The line MUST be the core's text unchanged: it names the role, the side that made the proposal and the side
  the request goes to.
- **FR-003**: Before any provider send (a new request or a resend), the panel MUST compute the change line for the
  saved request being sent (its profile, model and mock flag against the candidate's proposal detail). When that line is not empty and differs from the text in the change area, the panel MUST put the
  line in the area, set the status to "Not sent yet: the model for role <role> changed. Check the line above, then send
  again.", and send nothing (no consent question, no dispatch record, no sender call).
- **FR-004**: When the line is empty or equals the text in the change area, the send MUST go on exactly as before this
  feature.
- **FR-005**: The feature MUST send, switch and resend nothing itself; the offline route and every other refusal behave
  as before.

### Key Entities

- **Model side**: profile, model label and scripted-mock flag of the proposal (what made the candidate) or of the request
  (where it goes).
- **Change line**: the core's sentence for a role whose two sides differ.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a candidate made by one model and a request to another, the change area equals the core's line,
  character for character; for an unchanged model or the offline route it is empty.
- **SC-002**: With a counting scripted sender, the first send after an unseen change makes 0 calls and the next send
  makes exactly 1.
- **SC-003**: A resend of a saved request with another model is refused once in the same way.
- **SC-004**: The existing revision request panel test passes unchanged.

## Assumptions

- The candidate's proposal detail (MG-455) holds the role, profile, model and mock flag that made it; the request's side
  is the profile, model and mock flag of the request (MG-505).
- The core comparison and wording (MG-2515) are used as they are; no core change.
- The studio's other send paths (role tasks through the provider factory) keep their own consent previews; this part
  covers the revision request panel, the studio path where a role's candidate is sent again.
