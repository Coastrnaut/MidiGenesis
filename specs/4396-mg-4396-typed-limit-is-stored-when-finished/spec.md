# Feature Specification: A typed limit is stored when the typing is finished

**Feature Branch**: `feat/mg-4379-lost-setting-is-no-permission` (built together with MG-4379)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4396 "typing-a-limit-never-passes-through-unlimited". The Provider studio stores the cost limit at every key press and writes
the stored value back into the field. While "0.25" is typed the stored limit is 0 for a moment, and 0 means "no limit"; because the field is
rewritten between two keys, the typing may also end at another number. A limit is stored only when the typing is finished, and no request
uses a value in between. Every number field that protects money or the number of sends is checked.

## Clarifications

### Session 2026-12-23 (documented defaults; nobody was asked)

- Q: When is the typing finished? → A: With Enter, with Tab, or when the person goes to another field or button of the studio. Switching to
  another program or a message box that opens is not the end: the number may be half typed (FR-002).
- Q: Which limit holds for a request that is sent while a number is still being typed? → A: The stored one, the last the person finished. Only
  the buttons of the Provider studio itself take over the number in the field first, because the person sees it beside them (FR-003).
- Q: What does an emptied field mean? → A: Nothing: the stored limit stays and is shown again. "No limit" is only a typed 0 (FR-005).
- Q: Do the arrow keys and the arrows of the field also wait? → A: No. Each step is a whole number the person sees, so it is stored at once,
  as today (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cost limit I type is the one that counts (Priority: P1)

The person clicks into the cost limit, types 0.25 and presses Enter. The stored limit goes from the old value to 0.25 in one step.

**Why this priority**: for a moment "0" would mean that a paid request may cost any amount.

**Independent Test**: type "0.25" key by key over a stored limit of 5; read the stored limit after each key; press Enter.

**Acceptance Scenarios**:

1. **Given** a cost limit of 5, **When** the person marks it and types 0, the decimal mark, 2 and 5, **Then** the stored limit is 5 after each
   key, and the field shows exactly what was typed.
2. **Given** the same, **When** the person presses Enter, Tab or clicks another field, **Then** the stored limit is 0.25 and was never 0.
3. **Given** "0." was typed, **When** the person switches to another program or a message box opens, **Then** the stored limit is still 5, and the
   typing goes on when they come back.
4. **Given** "0.25" was typed but not finished, **When** a paid request is asked for elsewhere in the studio, **Then** it is judged by the
   stored limit of 5.

---

### User Story 2 - Every other limit behaves the same way (Priority: P1)

**Why this priority**: the request and token limits have the same "0 = no limit", and "Requests/session" on the Models page too.

**Independent Test**: type a number that begins with another valid number into each field; compare the stored settings after each key.

**Acceptance Scenarios**:

1. **Given** the request limit, the token limit, or on the Models page the tokens for each request, the waiting time or the requests for each
   session, **When** a number is typed, **Then** no stored setting changes before the typing is finished.
2. **Given** any other number field of the studio that protects money or the number of sends, **Then** its number is read only when the person
   presses the button that uses it.

---

### User Story 3 - The buttons beside the limits use the number I see (Priority: P2)

**Why this priority**: on some systems a click on a button does not leave the field, and the person would confirm a number they do not see.

**Independent Test**: type a limit without finishing it, press "Use these limits", then "Check status"; read the stored limit.

**Acceptance Scenarios**:

1. **Given** limits that count as lost (MG-4379) and a number typed but not finished, **When** "Use these limits" is pressed, **Then** the typed
   number is stored and confirmed.
2. **Given** a number typed but not finished, **When** "Check status" or a button of the test batch is pressed, **Then** the typed number is
   stored before the request is judged.

### Edge Cases

- The field is emptied and left: the stored limit is shown again, nothing changes.
- A number outside the range is typed: the field does not take the extra digit, as today.
- The same number is typed again: it is stored too when the typing ends (MG-4318), also when another program changed it meanwhile.
- The studio is closed while a number is being typed: a number that was not finished may be lost; the stored limit stays. It is never replaced by a
  part of the number.
- Two pages show the same kind of limit (Provider studio and Models page): each stores only its own field.
- A decimal comma instead of a point: what the field accepts depends on the language of the computer, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The request, token and cost limits of the Provider studio, and the tokens for each request, the waiting time and the requests for
  each session of the Models page MUST be stored only when the typing is finished. Until then no stored setting MUST change and the field MUST
  NOT be rewritten.
- **FR-002**: Enter, Tab and going to another field or button of the studio MUST count as finished. Switching to another program, or a window
  or list that opens over the field, MUST NOT.
- **FR-003**: "Use these limits", "Check status" and the buttons of the test batch in the Provider studio MUST first store a number that is
  still being typed in the three limits of that page.
- **FR-004**: No request MUST be judged by a number that was only passed while typing.
- **FR-005**: An emptied field MUST NOT mean "no limit"; the stored limit stays.
- **FR-006**: Steps by the arrow keys or the arrows of the field MUST be stored at once, as today.
- **FR-007**: Every number field of the studio that limits money, tokens, requests, calls, songs or usage MUST either follow FR-001 or be read
  only when the person presses the button that uses it. The list of all these fields with the way each is read MUST be part of this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: While "0.25" is typed, the stored cost limit is the old one after 4 of 4 keys, and 0.25 after the end: 2 different stored values
  in all, never 0.
- **SC-002**: For 6 of 6 fields of FR-001, 0 stored settings change while a number is typed, and exactly 1 after it is finished.
- **SC-003**: 0 number fields of the Provider studio, the Models page and the provider parameters store anything at a key press.
- **SC-004**: Each case above fails on the code before the repair, or is named as already right; a planted fault makes exactly its case fail.

## Assumptions

- The transcript time already waits for the end of the typing (MG-4173) and is only kept by the test of SC-003.
- What a limit means and how a lost one is confirmed belongs to MG-4379; that a page keeps newer values of another program belongs to MG-4318.
- The command line has no fields; its limits come whole from the command. Nothing changes there.
- Turning the mouse wheel over a limit still changes it step by step as today; this feature is about typing.
- Privacy and consent do not change: this feature sends nothing, repeats nothing and asks no other provider.
- Public page that names these fields: docs/guides/ai-composer.md and docs/guides/privacy-security.md name the limits, not when they are
  stored; one sentence is added where the Provider studio's limits are explained.
