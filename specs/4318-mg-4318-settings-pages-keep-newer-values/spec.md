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
  field differs from what the page last showed as stored. The others keep the stored value.
- Q: A detected model brings an output limit; what if the person changed the output limit elsewhere since AI settings was opened? → A:
  The person's limit stays, as long as it fits the model's context; otherwise the model's limit is taken. All other limits always stay.
- Q: Provider parameters and the Models panel both hold a request limit, an output limit and a timeout; does a limit set in the Models
  panel become a parameter? → A: No. They stay two records, so neither ever raises the other. Apply passes a changed parameter on to the
  Models panel, and only a changed one.
- Q: Is the person told when a page finds a newer setting? → A: No message. The page shows the newer value after the save.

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
3. **Given** the same, **When** the person presses Reset to automatic, **Then** every parameter is automatic, the limits too: the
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

### Edge Cases

- Two places changed the same setting: the last one the person pressed wins, for that setting only.
- The person picks in the Models panel the network mode that the panel shows already, while another program stored a different one:
  the picked mode is stored, because the person pressed it.
- A field in AI settings holds text that is not saved yet, and another step on that page is saved: the text stays in the field.
- The stored key file or the chosen account was changed elsewhere: a change in the Models panel keeps it, and the panel uses it from
  then on.
- An entry is removed from a list of hosts that another program has changed: the entry the person selected is removed, no other.
- The person types a model or an address for the provider the Models panel shows, while another program chose a different provider: it
  is stored for the provider the person saw, and the newer choice of the provider stays.
- An output limit is raised above the local model's context for a moment, while the person types: the local connection's values are
  still there when the limit fits again, as today.
- A save is refused (an address that is not on this computer, a limit out of range): nothing is stored, as today.
- Connect AI and "use the local model" of the start screen set the limits for the model that is connected: stays as it is. They
  read the stored settings at the press.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every save of provider settings, network settings, provider parameters and Provider studio settings MUST start from the
  settings stored at that moment and MUST change only the settings the person changed with that step.
- **FR-002**: In AI settings this MUST hold for the pinned model, Save local connection, Remove local connection and Use detected
  model. Of the local connection only the fields that the person changed on the page MUST be stored. Use detected model MUST keep an
  output limit that was changed elsewhere since the page was opened, if it fits the model's context.
- **FR-003**: In the Models panel it MUST hold for every control that stores something: provider, model, address, each of the 3
  limits on its own, workspace id, streaming, prompt cache, batch offer, consent for this computer, key file, account, network mode,
  approved hosts and approved servers.
- **FR-004**: In the provider parameters, Apply MUST store only the parameters the person changed in the panel. It MUST change a limit
  of the Models panel only when that parameter was changed, or when the parameter follows from a changed one and the limit was not set
  elsewhere. A limit of the Models panel MUST NOT become a parameter. Reset to automatic MUST set all parameters and limits.
- **FR-005**: In the Provider studio it MUST hold for every control. The price row (model, prices, currency) is one setting.
- **FR-006**: When two places change the same setting, the last press MUST win, for that setting only.
- **FR-007**: After a save the page MUST show its settings as they are stored now (the provider parameters show the parameters, not the
  Models panel's limits). Text the person has not saved yet in AI settings MUST stay.
- **FR-008**: After Apply or Reset in Settings > provider parameters, the Models panel MUST show and use the new limits.
- **FR-009**: No key MUST appear in a message, log or test output, and no request MUST be sent by any of these saves.
- **FR-010**: The acceptance tests MUST go the person's way through the window and MUST fail when a page stores an old copy again
  (planted faults).

### Key Entities

- **Stored settings**: what the studio finds at its next start; shared by all pages and by a second studio program of the person.
- **Old copy**: the settings as a page read them earlier.
- **Changed setting**: a setting whose control the person pressed or whose field differs from what the page showed as stored.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 % of the saves of FR-002 to FR-005 a request limit lowered elsewhere meanwhile is still the lower one afterwards.
- **SC-002**: After each of these saves the stored settings differ from those before it only in the settings of that step.
- **SC-003**: With the same setting changed in 2 places, the stored value is that of the last press.
- **SC-004**: The existing tests of these pages pass unchanged.

## Assumptions

- Within one program, AI settings, the Models panel, the provider parameters and Connect AI store the same settings. A second program
  of the same person stores them too.
- Two saves of two programs in the same instant are not covered; the person presses one button at a time.
- Settings in a place of their own stay as they are: the Claude Code route, the stored keys, the choice "AI or offline" of the start
  screen and the list of known provider profiles. The Claude Code route keeps an old copy too, for two programs; the plan names it for
  an id of its own.
- Public pages that name this behaviour are listed in the plan. This feature changes no control and no name of one.
