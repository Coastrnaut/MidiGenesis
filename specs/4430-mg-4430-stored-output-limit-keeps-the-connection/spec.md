# Feature Specification: A stored output limit keeps the local connection's values

**Feature Branch**: `fix/mg-4370-4430-lost-edits`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4430: "Storing an output limit that does not fit the local model's context (9000 against 8192) resets that connection's context,
timeout and switches. The panel guards this only while a number is typed; another window or program storing the limit loses the values."

## Overview

A person has set up a local model: its context length (8192 tokens), its own timeout, and two switches that say whether it can use tools and
structured answers. The output limit is a separate setting that every provider shares. When a larger limit is stored (9000) by another window
of the studio, by a second studio program or by a command, the program finds that 9000 does not fit into 8192 and silently sets the context
length, the timeout and both switches back to their first values. The person's setup is gone, and lowering the limit again does not bring it
back. The next request is then sent without a check of its length, with tools the model cannot use.

After this feature a stored limit changes the limit and nothing else. That the two numbers do not fit is said in words, and a request that does
not fit is refused before anything is sent.

## Clarifications

### Session 2026-12-23 (documented defaults, reversible)

- Q: Is a limit that does not fit refused, or stored and marked? → A: stored and marked. The limit is shared by all providers, and 9000 can be
  right for Claude.
- Q: Does the note stop all requests to the local model? → A: no. Many requests ask for less than the whole limit and do fit; each request is
  checked on its own, as before.
- Q: Where is the note shown? → A: in the status line of the Models panel, instead of "Ready". When requests are not possible for another reason,
  that reason stays there: it comes first.
- Q: Is the output limit lowered by itself when it does not fit? → A: no, except where it is today: when the person changes the context length
  in the provider parameters, uses a detected model, connects Claude with a key (it lowers the output limit too, MG-4472), or presses Reset to automatic
  in the provider parameters.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My local connection stays as I set it (Priority: P1)

The person stores a larger output limit in one place. The local model's context length, timeout and switches stay as they were, in the
settings and in every window.

**Why this priority**: it is the lost work of this id. A person does not notice the loss: nothing is said.

**Independent Test**: store a local connection with four values that are not the first values, let another program store the limit 9000, and
compare every stored setting.

**Acceptance Scenarios**:

1. **Given** a local connection with context length 8192, a timeout of 300 s and both switches off, **When** another program stores the output
   limit 9000, **Then** only the output limit changed in the settings.
2. **Given** scenario 1, **When** the person then changes any other setting in the Models panel, **Then** only that setting changes.
3. **Given** scenario 1, **When** the limit is set back to 1200, **Then** the connection works as before, with all four values.
4. **Given** one stored value of the connection is damaged (not a number, or outside its range), **When** the settings are read, **Then** only
   that value goes back to its first value; the others stay.

---

### User Story 2 - I am told that the numbers do not fit (Priority: P1)

While the output limit is as large as the context length or larger, the Models panel says so, with both numbers and what to do. A request that
does not fit is not sent, and the message names the numbers.

**Why this priority**: keeping values that do not fit is only right when the person learns of it and nothing wrong is sent.

**Independent Test**: the same start; read the status line of the Models panel, send a request to a stand-in server and count what reaches it.

**Acceptance Scenarios**:

1. **Given** the local server is chosen, with context length 8192 and output limit 9000, **When** the person looks at the Models panel, **Then**
   its status line names 9000 and 8192 and says to lower the limit or to raise the context length.
2. **Given** the same, **When** a request that asks for the whole limit is made, **Then** nothing is sent and the message names the limit
   and the context length.
3. **Given** the same, **When** the limit is set to 1200, **Then** the note is gone.
4. **Given** Claude is chosen, **Then** the panel says nothing about the local model's context length.

---

### User Story 3 - Other settings can still be saved (Priority: P2)

While the numbers do not fit, the person can still change the address or the model of the local connection and the other provider parameters.
A context length that the person types themselves is still checked.

**Why this priority**: today these saves work because the values were thrown away; keeping the values must not block them.

**Independent Test**: the same start; save another address in AI settings, then a context length of 4096, then another timeout in the
provider parameters.

**Acceptance Scenarios**:

1. **Given** the numbers do not fit, **When** the person saves another address in AI settings, **Then** only the address changes.
2. **Given** the same, **When** the person types a context length that is not larger than the limit and saves, **Then** it is refused with the
   reason and nothing changes, as today.
3. **Given** the same, **When** the person changes only the timeout in the provider parameters of the local model and presses Apply, **Then**
   the output limit stored elsewhere stays.
4. **Given** the same, **When** the person changes the context length there and the limit does not fit the new one, **Then** the limit is lowered to
   the one derived for the model, as today.

### Edge Cases

- **Context length unknown (0)**: nothing to compare; no note, no check of the length, as today.
- **Limit equal to the context length**: does not fit, because nothing is left for the input.
- **While a limit is typed (12000 on the way to 1200)**: the values stay; they are stored all the time now.
- **A connection that was reset before this feature**: its values are gone and cannot be brought back.
- **An older program on the same settings**: it still resets the values; this feature cannot change it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Storing settings MUST store the local connection's context length, timeout and switches as they are given, whether or not the
  output limit fits the context length.
- **FR-002**: Reading settings MUST give these values as they are stored, whether or not the limit fits.
- **FR-003**: A single stored or given value outside its own range MUST be replaced by its first value (0) without changing the others.
- **FR-004**: The connection used for a request MUST carry the stored values, so that a request whose estimated input and output limit are larger
  than the context length is refused before anything is sent, with the numbers in the message.
- **FR-005**: While the local server is chosen, nothing else stops requests and the limit does not fit a known context length, the status line of the Models panel MUST name
  both numbers and say what to change. In every other case the line MUST stay as it is today.
- **FR-006**: In AI settings a context length MUST be checked against the limit only when the person changed it. A save of another field MUST
  work while the numbers do not fit.
- **FR-007**: Apply in the provider parameters MUST lower a limit that does not fit only when this Apply changed the context length.
- **FR-008**: Nothing else of the settings MUST change: the ranges, the names under which they are stored, and what each control changes
  (contract of MG-4318, whose paragraph on a limit that doesn't fit was corrected with this feature; it and every row of the table hold).
- **FR-009**: The public page that names this behaviour, `docs/guides/ai-composer.md` (setting up a local model, step 4), MUST say what
  happens when the limit does not fit.

### Key Entities

- **Local connection**: address, model, context length (0 = unknown), timeout (0 = the general one), switches for tools and structured answers.
- **Output limit**: the largest answer of one request, shared by all providers.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After another program stored 9000 against 8192, exactly 1 stored setting differs. Today 5 differ.
- **SC-002**: Of requests that do not fit, 0 reach the server, and the message names both numbers.
- **SC-003**: With numbers that do not fit, the Models panel names both in 1 of 1 cases; with numbers that fit, an unknown context length or
  Claude chosen it does so in 0 of 3.
- **SC-004**: The tests of MG-4318 stay green without a change of their expected values.
- **SC-005**: Each planted fault (reset at the save (FR-001), reset at the read (FR-002), reset for the request (FR-004), no note (FR-005), address
  refused (FR-006), limit lowered (FR-007)) makes
  its named test fail.

## Assumptions

- The limit is stored rather than refused: it may be meant for Claude, and MG-4318 promises that a press stores what was pressed.
- No migration: values that were reset earlier cannot be known.
- The studio's estimate of the input length stays as it is.

## Dependencies

- MG-4318 (what a save changes) and MG-178 (local model values and the check before sending). Only that paragraph of MG-4318's contract is
  edited.
