# Feature Specification: MG-2576 One-step Claude connect: retired saved model on reopen, one flow with consent and LM Studio

**Feature Branch**: `feat/r7-g008-privacy` (spec directory `2576-mg-2576-extends-mg-587-one-step-claude-connect-privacy-provider-cons`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2576 extends the passed MG-587 one-step Claude connect (rule 8, source R8-303). AC-1: a
retired saved model is announced on reopen, no request is sent, the offer updates the setting and the next AI step uses the
new model. AC-2: LM Studio loopback detection in this flow (MG-589), File > Connect AI, the settings AI section, and the
consent statement before connecting (MG-585/592)."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: What exactly does the reopen announcement say? → A: "The saved Claude model <id> is retired. Nothing was sent. Use
  <offered id> instead?" and, with no replacement, "The saved Claude model <id> is retired. Nothing was sent. Connect again to
  choose a model."
- Q: When the saved model was pinned, does accepting keep it pinned? → A: Yes: accepting pins the offered model, because the
  person chose it; a model chosen by the newest-Opus default stays unpinned.
- Q: Which hosts count as loopback for the local offer? → A: 127.0.0.1 (any 127.x.y.z), ::1 and localhost, compared without
  case; anything else gets no offer.

### Session 2026-12-26

Decided by the engineering lead (T014 and the retired-model repair, which also covers MG-4587); the question's wording is on the
owner's list.

- Q: May Connect AI look for a model server on this computer before the person agrees? → A: No. It asks first: "Look for an AI
  model that runs on this computer? Only this computer is checked, and nothing is contacted until you choose Allow. Allow covers this look only." with "Allow" and "Do not allow";
  "Do not allow" is preselected. Not allowing goes on to connecting Claude; the answer is not stored.
- Q: Does a model count as retired when only its retirement date in the kept list has passed? → A: Yes, from the day after that
  date (UTC). The text then says "was due to retire on <date>, so it won't be used." instead of "is retired. Nothing was sent.". A missing or unreadable date counts as not stated. Such a model is
  never offered.
- Q: What happens when the answer to the announcement cannot be saved? → A: The window says so, names the model that is still saved
  and that nothing was sent.
- Q: When is the kept list renewed? → A: At each connect, and when a check of the key read a newer list; the saved model and every
  other setting stay as they are.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A retired saved model is announced on reopen, nothing is sent (Priority: P1)

A person connected Claude earlier; the model chosen then is saved with the settings, together with the model list the
provider returned at that connect. Since then that list marks the saved model retired (for example after a later connect on
another song refreshed the kept list). When the studio reopens, it says so in plain words, sends nothing, and offers the newest
Opus of the kept list. If the person accepts, the saved model changes and the next AI step uses it. If the person declines,
nothing changes and no AI step runs on the retired model without the person knowing.

**Why this priority**: a retired model fails every request; using it silently wastes the person's time and money.

**Independent Test**: from a saved model and a kept list in which it is retired, the reopen check gives the announcement, 0
requests and the offer; accepting gives the new saved model and the next step's model; with no kept list it gives no
announcement (the old route).

**Acceptance Scenarios**:

1. **Given** a saved model that the kept list marks retired, **When** the studio reopens, **Then** the announcement names the
   retired model and the offered model, the number of requests sent is 0, and the offer is the newest non-retired Opus of the
   kept list.
2. **Given** that announcement, **When** the person accepts the offer, **Then** the saved model becomes the offered model and
   the next AI step uses it.
3. **Given** that announcement, **When** the person declines, **Then** the saved model is unchanged and the next AI step is
   held with the reason "the saved model is retired".
4. **Given** a saved model with no kept list (settings from before this feature) or a list that does not mention it, **When**
   the studio reopens, **Then** nothing is announced and the old route applies.
5. **Given** a kept list with no non-retired Opus, **When** the studio reopens, **Then** the announcement says the model is
   retired and that no replacement is offered; the person can connect again.

### User Story 2 - One connect flow from both entry points, consent first, LM Studio offered (Priority: P2)

The person can start the connect from File > Connect AI or from the AI section of the settings; both start the same flow.
The flow asks before it looks for a model on this computer, and shows the consent statement before anything connects. When a running LM Studio is found on this computer (loopback
only), the same flow offers it next to Claude.

**Independent Test**: the flow steps from both entry points are the same ordered list; the consent statement comes before the
connect step; the LM Studio offer appears only when a loopback server was detected, and never for a remote host.

**Acceptance Scenarios**:

1. **Given** either entry point, **When** the flow is built, **Then** both give the same steps in the same order, with the
   consent statement before the connect step.
2. **Given** a running LM Studio detected on 127.0.0.1, **When** the flow is built, **Then** it includes the offer of that local
   model before the connect step's choice.
3. **Given** File > Connect AI is opened, **When** the person has not answered the question, or answered "Do not allow", **Then** 0
   connections are opened on this computer or anywhere else; after "Do not allow" the Claude step opens.
4. **Given** a detected server on a host that is not loopback, **When** the flow is built, **Then** no local offer appears.

### Edge Cases

- A saved model id that the person pinned is still announced when retired; the pin is not silently replaced (accepting changes
  the pin only by the person's choice).
- A kept list entry with an unknown lifecycle counts as active (MG-587's parsing default).
- The announcement never contains the key or any account detail.
- Detection that found nothing gives the flow without a local offer.
- Closing the question with Escape or Enter counts as "Do not allow".
- A connect that changed the settings while a key check ran keeps its own list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reopen check MUST take the saved model id and the model list kept with the settings, and give: whether the
  saved model is retired, the announcement text, the requests sent (always 0) and the offered model (the newest non-retired Opus
  of the kept list, by MG-587's order) or none. Retired means: marked so in the kept list, or its retirement date there is before
  today (UTC).
- **FR-002**: With no kept list, or a kept list that does not list the saved model, the check MUST announce nothing and keep the
  old route.
- **FR-003**: Accepting the offer MUST give the updated saved model; the next AI step MUST use the saved model when it is not
  retired, and be held with reason `connect.saved_model_retired` while a retired model is kept.
- **FR-004**: The connect flow MUST give the same ordered steps for the entries `file_connect_ai` and `settings_ai_section`:
  `consent_statement`, then `local_offer` (only when a loopback LM Studio was detected), then `connect`.
- **FR-005**: The local offer MUST only appear for a detected server whose host is loopback (any 127.x.y.z, ::1 or localhost,
  without case).
- **FR-006**: CTest `backlog.r8_303.ac01` (FR-001..FR-003) and `backlog.r8_303.ac02` (FR-004, FR-005) MUST each reject a planted
  decision reverted to the passed MG-587 behaviour: the saved retired model used silently (no announcement, the next step runs
  on it) for ac01; the consent statement after the connect, or the local offer missing or shown for a remote host, for ac02.
- **FR-007**: File > Connect AI MUST ask before it looks for a model server on this computer, with "Do not allow" preselected, and
  MUST open no connection before "Allow".
- **FR-008**: When the answer to the announcement cannot be saved, the window MUST say so and name the model that is still saved.
- **FR-009**: A check of the key that read the account's model list MUST replace the kept list and change no other setting.

### Key Entities

- **Saved connection**: saved model id, kept model list (id, line, lifecycle, release date, list order), pinned flag.
- **Reopen check**: retired (yes/no), announcement, requests sent, offered model id.
- **Connect flow**: entry, ordered steps, local offer (model, host) when present.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests are sent by the reopen check in every case.
- **SC-002**: After accepting, 1 of 1 next AI steps uses the offered model; after declining, 0 AI steps run on the retired model.
- **SC-003**: Both entry points give identical step lists (2 of 2), consent first in both.
- **SC-004**: Both planted reverted decisions are rejected (2 of 2).
- **SC-005**: 0 connections reach a counting server on this computer before "Allow" and after "Do not allow".

## Assumptions

- The window parts (the File menu item, the settings page section, the reopen dialog and showing the announcement) belong to
  the studio window's area (src/gui, slot 8) and are a split of this id; this id delivers the decisions they call.
- Keeping the model list with the saved settings at connect time is written by that window/settings split; this id defines the
  data it needs and treats its absence as the old route.
- Detection of LM Studio is MG-589's; this id takes its result (host, model) as input.
- Synthetic lists and detection results only; no request is sent.
