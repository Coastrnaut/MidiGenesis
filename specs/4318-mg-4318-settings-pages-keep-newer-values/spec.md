# Feature Specification: A settings page changes only what the person changed there

**Feature Branch**: `fix/mg-4318-settings-pages-keep-newer-values`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4318 (cost fault, found by the independent reading of MG-4286). Some pages of the studio read the settings for AI
providers once and keep that copy. When the person changes one thing there, the page stores its whole copy. A request limit that was
lowered elsewhere meanwhile comes back at its old, higher value, and so can an old model, provider or network mode. Nobody is told.

## Clarifications

### Session 2026-12-23

Nobody could be asked in this run. The first answer is the lead's; the others are documented defaults and can be changed.

- Q: What happens when two places changed the same setting? → A: The last one the person pressed wins, and only for that setting.
- Q: A page has several fields and one button (Save local connection, Apply); which of its settings count as changed? → A: Those whose
  field differs from what the page last showed as stored, or was typed again. The others keep the stored value.
- Q: A detected model brings an output limit; what if the person changed the output limit elsewhere since AI settings was opened? → A:
  The person's limit stays, as long as it fits the model's context; otherwise the model's limit is taken. All other limits always stay.
- Q: Provider parameters and the Models panel both hold a request limit, an output limit and a timeout; does a limit set in the Models
  panel become a parameter? → A: No. They stay two records, so a parameter the person did not change never
  raises a limit; Reset sets them all. Apply passes a changed parameter on to the Models panel, and only a changed one.
- Q: Is the person told when a page finds a newer setting? → A: No message. The page shows the newer value after the save.
- Q: May a page act on its old copy when nothing is saved, for example Detect in AI settings? → A: No. An action and a text that says
  who receives something use the stored settings (lead, after the independent reading).
- Q: The Models panel shows the address and model of the local server a second time, for "Test connection" and local planning; which
  ones count after a change in AI settings? → A: The stored ones. Both follow as soon as the stored ones change (lead).
- Q: What happens to prices that are typed and not applied when something else is pressed? → A: They stay as typed, are not used, and
  the page says so until Apply prices is pressed (lead).
- Q: May a change of another Provider studio setting store the transcript retention? → A: No, only a change of the retention itself,
  with the question of MG-4173 (lead).
- Q: The page shows Offline, another program chose Claude meanwhile, and the person chooses Offline again; is that a change? → A: Yes. What
  the person chooses or types is stored, also when the page shows it already (lead, after the second independent reading). Only leaving
  a field without typing stores nothing.
- Q: Where does the page say what happened to a typed model when Replace key is pressed next? → A: In a line of its own under the
  model, so that the message about the key does not replace it (lead).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - AI settings leaves my newer limits alone (Priority: P1)

The person has AI settings open. In the Models panel they lower the requests per session and choose another model. Back in AI
settings they pin a model, save the local connection, remove it, or use a detected model. The lower limit and everything else they
set in the Models panel stay.

**Why this priority**: a limit that silently rises again lets the studio send more paid requests than the person allowed.

**Independent Test**: the studio window with AI settings open; the limit is lowered in the Models panel, then each of the 4 buttons
or fields is used; the stored settings are read.

**Acceptance Scenarios**:

1. **Given** AI settings was opened and the requests per session were then lowered and the Claude model changed in the Models panel,
   **When** the person pins a model, saves the local connection, removes it or uses a detected model, **Then** the lower limit, the
   Claude model and every other setting that this step is not about stay as last set.
2. **Given** the local model was changed in the Models panel meanwhile, **When** the person changes only the address in AI settings
   and saves the local connection, **Then** the new address and the newer model are stored, and the page shows both.
3. **Given** the person ticked "Ask before contacting model servers on this computer" in the Models panel, **When** they press Detect in
   AI settings, **Then** no server is contacted, and the page says that a consent is needed.
4. **Given** AI settings is open, **When** the person chooses another provider in the Models panel, **Then** "What is sent and to whom"
   names the new receiver at once.
5. **Given** a pasted key and a model id that was just typed, **When** the person presses Replace key, **Then** the model and the key are
   both stored, the lower limit stays, and the page shows the message about the model and the one about the key.

---

### User Story 2 - The Models panel leaves my newer settings alone (Priority: P1)

The person lowers the requests per session in Settings > provider parameters, or a second studio program stores another setting. In
the Models panel they then switch streaming on, change the timeout or add a host. Only that changes.

**Why this priority**: the Models panel is where most provider settings are changed, and it stores all of them at every change.

**Independent Test**: the provider parameters are applied with a lower limit, then another control of the Models panel is used; and
the stored settings are changed as a second program does it, then a control of the Models panel is used.

**Acceptance Scenarios**:

1. **Given** the requests per session were lowered in the provider parameters, **When** the person looks at the Models panel, **Then**
   it shows the lower limit; **and When** they switch streaming or change the timeout there, **Then** the lower limit stays.
2. **Given** another program stored a lower limit, another model, another provider or another key file, **When** the person changes one
   other setting in the Models panel, **Then** only that setting changes.
3. **Given** another program stored the network mode Offline, **When** the person adds or removes an approved host or a server of the
   local network in the Models panel, **Then** the mode stays Offline and the panel shows it.
4. **Given** the local server is in use, **When** the person saves another local connection, uses a detected model or removes the local
   connection in AI settings, **Then** "Test connection" and local planning use the new address and model, or none after the removal.
5. **Given** the Models panel or the Provider studio shows the provider Offline and another program chose Claude, **When** the person chooses
   Offline there again, **Then** Offline is stored.
6. **Given** a page shows a limit and another program raised it, **When** the person types the limit that is shown once more, **Then** the
   limit the person typed is stored.

---

### User Story 3 - The provider parameters leave my newer limits alone (Priority: P1)

The person lowers the requests per session in the Models panel, or in the parameters of the Connect window. In Settings > provider
parameters they then change the effort and press Apply. The lower limit stays.

**Why this priority**: as for story 1: a limit rises without a word.

**Independent Test**: two parameter panels on the same settings, and the Models panel beside one of them.

**Acceptance Scenarios**:

1. **Given** the parameters were opened, and the requests per session were then lowered in the other parameters panel, **When** the
   person changes the effort in the first one and presses Apply, **Then** the lower limit stays and the panel shows it.
2. **Given** the requests per session were lowered in the Models panel, **When** the person changes the effort in the parameters and
   presses Apply, **Then** the Models panel's lower limit stays.
3. **Given** the same, and Claude is the chosen provider, **When** the person presses Reset to automatic, **Then** every parameter is automatic, the limits too: the
   button is about all of them.

---

### User Story 4 - The Provider studio leaves my newer limits alone (Priority: P2)

Two studio programs are open. In the first the person sets a lower cost limit in the Provider studio. In the second they tick "Share
the title". The lower cost limit stays.

**Why this priority**: the same fault, but only with two programs: within one program nothing else stores these settings.

**Independent Test**: the stored settings are changed as a second program does it, then a control of the Provider studio is used.

**Acceptance Scenarios**:

1. **Given** another program stored a lower limit for requests, tokens or cost, **When** the person changes another control of the
   Provider studio, or one of the other limits, **Then** the lower limit stays and the page shows it.
2. **Given** another program stored prices, **When** the person applies prices in the Provider studio, **Then** the applied price row
   is stored as a whole, and the limits stay.
3. **Given** the person typed a price and did not apply it, **When** they press another control of the Provider studio or change
   something in the Models panel, **Then** the text stays, the stored prices are still the ones used, and the page says that the typed
   prices are not applied.
4. **Given** the stored transcript retention cannot be read, **When** the person changes any other setting of the Provider studio,
   **Then** the stored retention stays as it is.

### Edge Cases

- Two places changed the same setting: the last one the person pressed wins, for that setting only.
- The person picks in the Models panel the network mode that the panel shows already, while another program stored a different one:
  the picked mode is stored, because the person pressed it.
- The same holds for the provider in the Models panel and in the Provider studio, for every limit, for the days transcripts are kept, and
  for a model id, an address and a workspace id that are typed again.
- The person goes through the fields with the Tab key and types nothing: nothing is stored.
- The person empties a limit field and leaves it: the field shows its value again, and nothing is stored.
- A field in AI settings holds text that is not saved yet, and another step on that page is saved: the text stays in the field.
  FR-007 names the exceptions.
- The stored key file or the chosen account was changed elsewhere: a change in the Models panel keeps it, and the panel uses it from
  then on.
- An entry is removed from a list of hosts that another program has changed: the entry the person selected is removed, no other.
- The person types a model or an address for the provider the Models panel shows, while another program chose a different provider: it
  is stored for the provider the person saw, and the newer choice of the provider stays.
- An output limit is raised above the local model's context for a moment, while the person types: the local connection's values are
  still there when the limit fits again, as today.
- A save is refused (an address that is not on this computer, a limit out of range, a price that is not a number): nothing is stored,
  as today. Refused prices stay in their fields, not applied.
- Another program stores prices while typed prices are not applied: the typed row stays; Apply prices stores it as a whole.
- A model id that is not valid is typed and Replace key is pressed: the key is stored, the stored model stays, and the line under the
  model says why.
- Connect AI and "use the local model" of the start screen set the limits for the model that is connected: stays as it is. They
  read the stored settings at the press.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every save of provider settings, network settings, provider parameters and Provider studio settings MUST start from the
  settings stored at that moment and MUST change only the settings the person changed with that step.
  Connect AI and "use the local model" also set the limits of the model they connect.
- **FR-002**: In AI settings this MUST hold for the pinned model, Save local connection, Remove local connection and Use detected
  model. Of the local connection only the fields that the person changed on the page MUST be stored; a changed address also takes the tick from
  "This server accepts a GBNF grammar". Use detected model MUST keep an
  output limit that was changed elsewhere since the page was opened, if it fits the model's context. Replace key changes only the key
  and the choice of it, as since MG-4286. The two boxes "This server accepts a GBNF grammar" and "Constrain plans to the MGL grammar"
  store at once, each only itself.
- **FR-003**: In the Models panel it MUST hold for every control that stores something: provider, model, address, each of the 3
  limits on its own, workspace id, streaming, prompt cache, batch offer, consent for this computer, key file, account, network mode,
  approved hosts and approved servers.
- **FR-004**: In the provider parameters, Apply MUST store only the parameters the person changed in the panel. It MUST change a limit
  of the Models panel only when that parameter was changed, or when the parameter follows from a changed one and the limit was not set
  elsewhere. One exception (MG-4430): when Apply changes the context length of the local model and the stored output limit does not
  fit it, the output limit is set to the one derived for the model (a known limit, see Assumptions). A limit of the Models panel MUST NOT become a parameter. Reset to automatic MUST set all parameters and limits. Both reach the limits of
  the Models panel only while the provider these parameters belong to is the chosen one; otherwise only the parameters are stored and the
  limits stay.
- **FR-005**: In the Provider studio it MUST hold for every control. The price row (model, prices, currency) is one setting. Only a
  change of the transcript retention MUST store the retention, after the question of MG-4173.
- **FR-006**: When two places change the same setting, the last press MUST win, for that setting only.
- **FR-007**: After a save the page MUST show its settings as they are stored now (the provider parameters show the parameters, not the
  Models panel's limits). Text the person has not saved yet in AI settings MUST stay, except that Remove local connection and Use detected model show the stored
  address, model and context length, a refused model id is replaced by the stored one, a press of Replace key empties the key field, also when the key is refused (known limits,
  see Assumptions), and after a refused Apply the provider parameters show the values in effect. In the Models panel a text is stored when the
  field is left; the address and model for "Test connection" and local planning are not stored there and follow FR-012. Prices that are typed and not applied MUST stay as typed, MUST NOT be used, and the page MUST say that they are not
  applied.
- **FR-008**: After Apply or Reset in Settings > provider parameters, the Models panel MUST show and use the new limits.
- **FR-009**: No key MUST appear in a message, log or test output, and no request MUST be sent by any of these saves.
- **FR-010**: The acceptance tests MUST go the person's way through the window and MUST fail when a page stores an old copy again
  (planted faults).
- **FR-011**: Detect in AI settings and "What is sent and to whom" MUST use the settings stored at that moment. "What is sent and to
  whom" MUST be shown again when the provider settings change in the Models panel.
- **FR-012**: The local address and model that the Models panel uses for "Test connection" and local planning MUST become the stored ones
  when the stored ones change and when the local server becomes the provider; and at the next change of any setting there, when the
  local server is the provider and the panel holds none.
- **FR-013**: The message about the pinned model MUST stay readable when another step of AI settings shows its own message.
- **FR-014**: A value that the person chooses or types MUST be stored also when the page shows this value already. This MUST hold for the
  provider in the Models panel and in the Provider studio, the network mode, the 3 limits of each of these two pages, the transcript retention
  (with the question of MG-4173), and the model id, address and workspace id of the Models panel. It MUST hold for the pinned model of AI settings;
  for the address, model and context length of the local connection when it is saved; and for the numbers and the effort of the provider
  parameters when they are applied. Leaving a field without typing MUST store nothing.

### Key Entities

- **Stored settings**: what the studio finds at its next start; shared by all pages and by a second studio program of the person.
- **Old copy**: the settings as a page read them earlier.
- **Changed setting**: a setting whose control the person pressed, or whose field was typed in or differs from what the page showed as stored.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 % of the saves of FR-002 to FR-005 (except Reset to automatic, and a press on that limit itself) a request limit lowered
  elsewhere meanwhile is still the lower one afterwards.
- **SC-002**: After each of these saves the stored settings differ from those before it only in the settings of that step.
- **SC-003**: With the same setting changed in 2 places, the stored value is that of the last press, also when the page showed this value before
  the press.
- **SC-004**: The existing tests of these pages pass unchanged.

## Assumptions

- Within one program, AI settings, the Models panel, the provider parameters and Connect AI store the same settings. A second program
  of the same person stores them too.
- Before MG-4430, storing an output limit that doesn't fit the local model's context also reset that connection's other settings
  (context, timeout and switches); since MG-4430 these values stay.
- Known limits: a refused model id is replaced by the stored one, and a pasted key is emptied (FR-007's exception); keeping such
  edits belongs to MG-4452. A change of the local context length can lower an output limit that was set elsewhere (FR-004's
  exception, MG-4430's rule); neither MG-4354 (a lowered limit reaches the running connection) nor MG-4452 covers it, and no id
  owns it yet.
- When the studio starts with the local server as the stored provider, the Models panel's own local address is empty until the first
  change, as today: nothing is contacted from it before.
- Two saves of two programs in the same instant are not covered; the person presses one button at a time.
- A page that is open does not take over by itself what a second program stores. Only "What is sent and to whom" in AI settings marks
  itself as out of date after a short time (MG-3942). When that program stores Offline, "Test connection" and local
  planning stay switched on here until the next press; the connection test itself reads the stored network mode before it sends.
- A switch with two states needs no rule of its own: a press always changes what it shows. The key file has the buttons Load key file and
  Stop using key file, which always store; typing the same path again does not.
- Settings in a place of their own stay as they are: the Claude Code route, the stored keys, the choice "AI or offline" of the start
  screen and the list of known provider profiles. The Claude Code route keeps an old copy too, for two programs; the plan names it for
  an id of its own.
- Public pages that name this behaviour are listed in the plan. This feature changes no control and no name of one.
