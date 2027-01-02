# Feature Specification: The model a window names is the model that is asked

**Feature Branch**: `feat/mg-4842-4844-shown-is-true`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4844 (privacy and money): "An open AI action window keeps the old model's name after the model changes, and then sends to the
new one. If they differ, send nothing, show the new model, and let the person press Create again. Check the other windows that name a model
before a send as well."

## Background (facts at 83fb93f28c, read in the code)

- The AI action window (Regenerate, Vary, Revise) isn't modal. It copies the connected model when it opens
  (`src/gui/context_ai_actions.cpp`, openAction). On Create the connection asks for the model of now and never compares it with the one in
  the window (`src/gui/ai_connection.cpp`, contextReply). So a change from the local model to Claude sends the music to Claude under the
  local model's name, and the stored request keeps the old profile.
- The question about an imported song names the model that the window copied.
- The Write panel shows the AI that is chosen now, but Send goes to the AI for which the preview was prepared. When the person changes from
  the Claude API to Claude Code between the two, the panel names Claude Code and the request goes to the paid API.
- Reported by the sweep SWEEP-U as U-4. Neighbours: MG-4106 (the API route refuses after a settings change), MG-4281, MG-4443, MG-4740.

## Clarifications

### Session 2026-12-25 (nobody could be asked; the recommended option was taken each time)

- Q: Does an open window change the name by itself when the connection changes, or at the press of Create? → A: At the press. A name that
  changes silently can be missed by a person who is about to press; the refused press makes the change visible.
- Q: What is kept when the connection itself refuses (User Story 2)? → A: The action's request was already recorded for the old model, as every
  action's is before it asks. It ends as failed with `ctx.model_changed` and 0 requests, so the record is true: that model wasn't asked.
- Q: When does the Write panel count the AI as changed? → A: When the AI it names now has another name than the one the request was prepared
  for, or when no AI can be used now (second session).

### Session 2026-12-25, second (after research's judgement J4844; nobody could be asked, the recommended option was taken)

- Q: What does the Write panel do when no AI can be used at the press, for example while the program still looks for a Claude Code that was
  just chosen? → A: It refuses and says so. The request isn't sent to the paid API of before.
- Q: Which model do the roles of "Compose with AI" ask, and where does the person see it? → A: The connected model of now. The page names it beside
  "Approve plan and generate" and compares at the press and after the recipient question, before the approval is stored.
- Q: Which AI do Regenerate, Vary and Revise use when Claude Code is chosen? → A: The stored connection (ruling 317, a reversible default). The window
  says where the request goes, whether it is paid, and that Claude Code isn't used for this action. MG-4926 makes Claude Code usable there.
- Q: What happens to the remaining alternatives when AI is switched off while they run? → A: They aren't asked. The answers that arrived are stored.
- Q: Is a replaced key or another Claude account a change of the model? → A: No. The recipient and the model that the person was shown stay the
  same. The window doesn't show the paying account; the Models panel does.

### Session 2026-12-25, third (after an outside judge's reading; the judge's repair was taken)

- Q: What does "whether it is paid" cover for a compatible model on another host? → A: The program can't know whether that host bills. It says "may be
  charged" for every model that may cost money, as the program's own rule for paid requests decides. The Claude API keeps "paid". A model on this
  computer has no word about cost. A missing price is said by MG-4890's own line ("There is no price for {model} yet. ...") and isn't repeated here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The AI action window never sends to a model it doesn't name (Priority: P1)

The person opens Vary while a local model is connected. They then connect Claude, go back to the open window and press Create.
Nothing is sent. The window now names Claude and says that the AI has changed. When they press Create again, Claude is asked.

**Why this priority**: music leaves the computer, and money is spent, without the person having seen the recipient's name.

**Independent Test**: open the window with stand-in model A, change to stand-in B, press Create twice.

**Acceptance Scenarios**:

1. **Given** an open action window that names A and a connection changed to B, **When** the person presses Create, **Then** neither model
   gets a request, nothing is stored, and the window names B and says that nothing was sent.
2. **Given** the window after scenario 1, **When** the person presses Create again, **Then** B gets the request and the stored record names B.
3. **Given** an imported song without a confirmed right to send it, **When** the person presses Create after the change, **Then** no question
   is asked for A; the question after the second press names B.
4. **Given** the window names A and AI was switched off meanwhile, **When** the person presses Create, **Then** nothing is sent and the window
   says why no model can be used.
5. **Given** the connection has not changed, **When** the person presses Create, **Then** one press is enough, as today.
6. **Given** the model was changed, or AI switched off, in the Models panel, **When** the person presses Create in the open window, **Then** scenarios 1, 3 and
   4 hold; a window opened after the change names the new model at once.
7. **Given** scenario 4 and an AI connected again, **When** the person presses "Preview again", **Then** the window names that AI and offers Create.
8. **Given** the refused press of scenario 1, **When** a second click or Enter follows within one second, **Then** nothing is sent.
9. **Given** Claude Code is chosen in the settings, **When** the person opens Vary, **Then** the window names the connection that the request goes to and says
   that Claude Code isn't used for this action.

### User Story 2 - The connection refuses a request made for another model (Priority: P1)

A change can also reach the settings without the window hearing of it, for example from a second studio window. The connection itself
therefore compares before it asks for consent or sends.

**Why this priority**: the window's own check depends on being told; the last step before the send must not.

**Independent Test**: hand the connection an action made for A while B is configured.

**Acceptance Scenarios**:

1. **Given** B is configured, **When** an action made for A reaches the connection, **Then** there is no request and no consent question, the
   action ends as failed with a reason that names both models, and the window then names B.
2. **Given** the local model could not be reached and the person accepted the one-time cloud offer that named the cloud model, **When** the
   action goes on, **Then** its one request goes to that cloud model, as today.

### User Story 3 - The Write panel sends only to the AI it names (Priority: P2)

The person prepares a brief for the Claude API and then chooses Claude Code. The panel names Claude Code. Pressing Send sends nothing and asks
for a new preview.

**Why this priority**: the same fault on a second screen, but only with a preview left open across a change of the AI.

**Independent Test**: prepare a send with stand-in A, make B the chosen AI, press Send.

**Acceptance Scenarios**:

1. **Given** a preview prepared for A and B chosen since, **When** the person presses Send, **Then** neither gets a request, no send is recorded
   in the song, and the text says that the AI changed and that a new preview is needed.
2. **Given** the new preview, **When** the person presses Send, **Then** B gets one request.
3. **Given** a preview prepared for the Claude API and a Claude Code chosen since whose program isn't found yet, **When** the person presses Send, **Then**
   nothing is sent, and the text says that no AI can be used now.

### User Story 4 - "Compose with AI" asks only the model it names for the roles (Priority: P1)

The person reads a plan that A made. They change the connection to B, return and press "Approve plan and generate". Nothing is approved or sent. The page now
names B. The next press approves the plan, and the roles ask B.

**Why this priority**: one press can start up to 32 paid requests.

**Independent Test**: show a plan with stand-in A connected, change to B, press Approve twice.

**Acceptance Scenarios**:

1. **Given** a model's plan under review, **When** the page is shown, **Then** it names the model that the roles will ask, whether it is paid or may be charged, and the limit of 32 requests.
2. **Given** another model connected since, **When** the person presses Approve, **Then** the plan isn't approved, 0 requests are sent, and the page names the old and
   the new model.
3. **Given** the model changes while the connection asks its recipient question, **When** the question is answered, **Then** scenario 2 holds.
4. **Given** no further change, **When** the person presses Approve again, **Then** the plan is approved and generation starts.
5. **Given** no AI can be used, **When** the page is shown, **Then** it says that the roles run offline, and why.

### Edge Cases

- Same model name at another address: the profile differs, so it counts as a change.
- The model is changed while the question about an imported song is open: compared again after the question.
- The model is changed while a request is running: that request ends with the model it was sent to. The other alternatives of the same action
  stay with that model, which the window named when the person pressed Create.
- AI is switched off while a request is running: the remaining alternatives aren't asked; the answers that arrived are stored.
- The refusal of the connection cannot be recorded because the disk is full: the window says both, that the AI changed and that the action wasn't created.
- Another key or Claude account with the same model and address: no difference.
- The offline engine is chosen in the window: no model is asked, so nothing is compared.
- The model is changed and changed back before Create: nothing differs, so the request goes out.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Directly before an AI action asks a model, the action window MUST compare the model and profile it names with those the
  connection would use now.
- **FR-002**: When they differ, no request MUST be sent, no question MUST be asked and no action MUST be stored. The window MUST name the new
  model, prepare a new preview for it, and say that the AI changed, that nothing was sent and that Create must be pressed again.
- **FR-003**: The comparison MUST be made before the question about an imported song and again after it.
- **FR-004**: When no model can be used any more, the window MUST say why and MUST NOT offer Create for a model.
- **FR-005**: The connection MUST make the same comparison before its consent question and before the first request. On a difference it
  MUST refuse with the stable code `ctx.model_changed` and a reason that names both models. An action
  that was already recorded ends as failed with 0 requests.
- **FR-006**: A one-time cloud offer that the person accepted for this action MUST still go through.
- **FR-007**: The stored record of an action MUST name the model and profile that the window named when the person pressed Create.
- **FR-008**: The Write panel MUST NOT send a prepared request when the AI it names now is another one than the request was prepared for, or when no AI
  can be used now. It MUST say so, drop the preview and record no send. It MUST compare again after its question about an earlier reply.
- **FR-009**: Every other window that names a model before a send MUST be listed with the reason why its name is right, or be repaired.
- **FR-010**: No refusal of this feature may send again, switch to another model or fall back by itself.
- **FR-011**: Every way of changing the stored provider, model or address in the studio, the Models panel included, MUST reach the action window's comparison.
- **FR-012**: After a refused press the action window MUST keep Create off for 1 second and MUST take the keyboard focus from it.
- **FR-013**: The action window MUST say where its request goes ("Claude API", "LM Studio on this computer" or the host's name), the model, and what it can cost:
  "paid" for the Claude API, "may be charged" for every other model that may cost money, and nothing for a model on this computer. When Claude Code is chosen for the AI verbs, it MUST say that Claude Code isn't used for this action.
- **FR-014**: "Compose with AI" MUST name the model that the roles will ask, with the same words about cost (FR-013), beside its approval button, and MUST compare at the press and after the
  recipient question. On a difference it MUST NOT store the approval or send a request.
- **FR-015**: An action whose request failed or was refused MUST NOT be announced as stored with candidates in Approvals.

### Key Entities

- **Named model**: the model and provider profile that a window shows to the person before a send.
- **Model of now**: the model and provider profile that the stored settings lead to at that moment.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a change of the model, the first press of Create or Send leads to 0 requests, in all tested changes (local to cloud, cloud
  to local, another address, AI switched off, no AI usable), in the action window, the Write panel and "Compose with AI".
- **SC-002**: After the second press, exactly 1 request per alternative reaches the new model, and the record names it.
- **SC-003**: Without a change, the number of presses, questions and requests is the same as before.
- **SC-004**: With the comparison taken out, the tests for SC-001 fail.
- **SC-005**: The list of windows covers every place in the studio that names a model before a send.

## Assumptions

- The window doesn't change its text by itself when the connection changes, because a person who is about to press Create could miss that.
  The change is shown at the press.
- A one-time cloud offer names its recipient in its own question. The stored request keeps the local profile, and the candidate records the model
  that answered.
- MG-4106 retires a Claude API session after a change of its settings. This feature doesn't rely on it for the comparison.
- MG-4558 names the AI of a composer run that is resumed. MG-4926 is the use of Claude Code by Regenerate, Vary and Revise. Neither is part of this feature.
- The tests use stand-in models only.
- Built and tested on Windows; the code has no platform parts.
