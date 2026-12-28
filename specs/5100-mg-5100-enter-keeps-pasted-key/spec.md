# Feature Specification: Enter doesn't store a pasted Claude key

**Feature Branch**: `feat/mg-4864-safe-questions` (ledger id MG-5100, spec folder `specs/5100-mg-5100-enter-keeps-pasted-key`)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5100, ruling 299. Evidence: the source, read and not run.

## Background

- On the AI page of the settings a person pastes a new Claude key into a field and presses "Replace key". The stored key is then gone; the
  program keeps no copy of it.
- The page has more fields: pinned model, address, model and context length of the local AI. In a window with a preset button, Enter in
  any field presses that button. Whether it was "Replace key" before MG-5007 is read from the source only.
- MG-5007 took Enter away from the fields and the buttons of this page. No test had a pasted key in the field. This feature adds that proof.

## Clarifications

### Session 2026-12-26

Autonomous run: the question is answered with the recommended option (reversible, for the lead to see).

- Q: Should Enter in the key's own field store the pasted key, as a sign-in form would? → A: No. Storing replaces the old key for good; only the button does it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Enter keeps the stored key (Priority: P1)

A person who has pasted a key and presses Enter, there or in another field, still has the key that was stored.

**Why this priority**: the replaced key can't be brought back, and paid requests would go to another account.

**Independent Test**: paste an invented key, press Enter in every field, and look at an invented key store.

**Acceptance Scenarios**:

1. **Given** a stored key and another key pasted into its field, **When** the person presses Enter in any field of the page, with either
   Enter key of the keyboard, **Then** nothing is written to or removed from the key store, and the pasted key still stands in its field.
2. **Given** the same, **When** the person presses "Replace key", **Then** the pasted key is stored.

### Edge Cases

- "Replace key" is the preset button for any reason: Enter still doesn't press it.
- No key is stored yet: Enter stores none either. The way is the same; it isn't tested on its own.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Enter in a field of the AI page of the settings MUST NOT store, replace or remove a Claude key.
- **FR-002**: "Replace key" MUST store the pasted key when it is pressed by click or with the space key.
- **FR-003**: The proof MUST use invented keys and an invented store, and MUST NOT print a key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Enter in 100 % of the page's fields, with a pasted key, leads to 0 changes of the key store.
- **SC-002**: The planted fault, where "Replace key" is preset and Enter reaches it, turns the named test red.

## Assumptions

- The rule for the settings window as a whole is MG-5007. This feature changes nothing visible and brings no new words.
- MG-4855 changes the texts and adds a button on this page ("Stop using the key file"). It is made in the same way as the others, so the
  rule holds for it; when both are joined, the test runs on that page.
- "Remove key" in the Models panel, when the store refuses, is MG-4362. "Remove key" on this page asks nothing before it deletes; that is
  left as it is, for the owner to see.
