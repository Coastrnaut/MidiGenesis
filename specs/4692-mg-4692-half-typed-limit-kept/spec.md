# Feature Specification: A half-typed session limit is never stored as "no limit"

**Feature Branch**: `spec/high-4692-4695` (ledger id MG-4692, spec folder `specs/4692-mg-4692-half-typed-limit-kept`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4692 (reserve; MONEY, HIGH; reader finding d451-046): "provider_studio.cpp:1113 stores a half-typed '0.' as 0,
which means unlimited (MG-4396): refuse or keep the old value until a valid number; test with '0.', '', '-'."
Source: `C:/GIT/MidiGenesis-tmp/alloc-after-q.md`, entry 23:18.

## Background (facts at 3fc1a5524d)

- The Provider studio has three session limits, Max requests, Max tokens and Max cost, where 0 means "no limit"
  (`src/gui/provider_studio.cpp:251-257`, labels "Session ... limit (0 = unlimited)"). The provider panel has a fourth such
  field, Requests/session (`src/gui/panels.cpp:694`, "0 = no limit").
- MG-4396 made a typed limit count only when typing ends (Enter, Tab, another field or button), not key by key
  (`src/gui/typed_limit.h:1-29`, `provider_studio.cpp:258-259`, `panels.cpp:695`).
- Before "Use these limits", "Check status" and the batch buttons, `ProviderStudio::takeTypedLimits`
  (`provider_studio.cpp:1113-1115`) asks each limit field to take the text it shows as its number
  (`provider_studio.cpp:362`, `1118`, `1213`). The text "0." (a person on the way to "0.25") is read as the number 0, and the
  field's change handler stores it (`provider_studio.cpp:387-389` into `ProviderStudio::setBudget`, `955-`): the stored
  cost limit becomes 0, which means no limit. The same happens when the person presses Enter or Tab on "0.".
- The existing MG-4396 test `requestWhileTypingUsesStoredCost` (`tests/gui/test_mg4396_typed_limits.cpp:106-121`) checks a
  request sent while "0." is still in the field; it does not cover a button press or the end of typing on "0.".
- An emptied field keeps the stored limit today (`test_mg4396_typed_limits.cpp:170-181`), but silently.

## Clarifications

### Session 2026-12-24

Autonomous run: each question is answered with a documented default (lead decision, reversible). On money the conservative
option is taken.

- Q: Which typed texts count as a finished limit? → A: Only a plain written number: digits, optionally followed (cost only)
  by the field's decimal separator and at least one digit, within the field's range, with nothing else (leading and trailing
  spaces are ignored). Everything else is unfinished: "", "-", "+", ".", ",", "0.", "0,", "1e", "1e3", "0x1", "  ", "12a",
  a number above the range.
- Q: When is a typed zero taken as "no limit"? → A: Only when the text is exactly "0" (spaces around it ignored). Other
  texts whose value is zero ("0.0", "00", ".0", "0.0000") are refused as unfinished with the notice, which tells the person to
  type 0 for no limit. A deliberate "0" is still accepted and stored as no limit, as today.
- Q: Keep the old value, or refuse? → A: Both: the stored limit keeps its old value, the field shows the stored value again,
  and the action of a pressed button does not go ahead (nothing is sent, nothing is confirmed). Going ahead on the old value
  is refused because the old value may itself be "no limit" while the person was typing a limit.
- Q: Which fields? → A: The four fields where 0 means no limit (Provider studio Max requests, Max tokens, Max cost; provider
  panel Requests/session). The other number fields of these pages (Max tokens per request, Timeout, retention) have a minimum
  above 0 or no money meaning and keep their current behaviour; they are named as out of scope.
- Q: What does the person see? → A: One notice line on the page that holds the field, new text N1 (owner wording). The line
  stays until a valid number is entered in that field or the page is closed.

### Session 2026-12-24 (clarify)

- Q: Is the notice N1 available to screen-reader users? → A: Yes: N1 is the page note's text and its accessible
  description, and the keyboard focus stays in the refused field so the person can type again at once.
- Q: What happens when the window or page closes while a field holds an unfinished text? → A: Nothing is stored and nothing is
  asked; the stored value holds and the next opening shows it.
- Q: What about a cost typed with more decimals than the field shows (for example "0.25001" in a 4-decimal field)? → A: It is
  refused as unfinished with N1, never rounded silently, so the stored limit is always the exact number the person typed.

### Review 2026-12-24 (outside checklist review)

- Q: The cost field shows its stored value with 4 decimals ("0.0000" for no limit, "5.0000" for 5). Is that shown text refused
  when typing ends on it unchanged? → A: No. The text the field itself shows for the stored value is not a typed text: ending the
  typing on it changes nothing, stores nothing and shows no N1. Only a text that differs from it is checked against the
  finished-number rule. Without this, a refusal would put "0.0000" back and refuse it again at the next Tab.
- Q: The provider panel has no button that reads its limit. What is "a button press" there? → A: A click on any button of the
  panel. Where the click takes the keyboard focus it ends the typing like a click on another field; where it does not (some
  systems, MG-4396), the text stays in the field unfinished and nothing is stored. The stored value is unchanged either way.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A half-typed cost limit never turns into "no limit" (Priority: P1)

A person sets a Max cost of 0.25. They have typed "0." when they press "Check status", a batch button, "Use these limits",
Enter or Tab. The stored limit keeps its old value, the field shows it again, the page says the typed text was not taken,
and no request goes out.

**Why this priority**: this is the money fault: a session limit silently becomes unlimited.

**Independent Test**: the studio window offscreen with a mock adapter; type each unfinished text into Max cost, end the
typing each way, and read the stored limit, the field, the notice and the request count.

**Acceptance Scenarios**:

1. **Given** a stored cost limit of 5 and "0." typed in Max cost, **When** the person presses "Check status", **Then** the
   stored cost limit is still 5, the field shows 5, the notice N1 is shown and no request goes out.
2. **Given** a stored cost limit of 0 (no limit) and "0." typed, **When** the person presses a batch send button, **Then**
   nothing is sent, the stored limit is unchanged and N1 is shown.
3. **Given** "0." typed, **When** the person presses Enter or Tab, **Then** the stored limit is unchanged and N1 is shown.
4. **Given** "0." typed, **When** the person presses "Use these limits", **Then** nothing is confirmed (a lost limit stays
   unconfirmed) and N1 is shown.
5. **Given** "0.25" typed, **When** the typing ends, **Then** 0.25 is stored and no notice is shown (unchanged MG-4396
   behaviour).

---

### User Story 2 - Every "0 = no limit" field follows the same rule (Priority: P1)

The same rule holds for Max requests, Max tokens and the provider panel's Requests/session.

**Independent Test**: the same planted texts in each of the four fields.

**Acceptance Scenarios**:

1. **Given** each of the four fields and each unfinished text of the list, **When** the typing ends in each of the four ways
   (Enter, Tab, a click on another field, a button press), **Then** the stored value is unchanged, the field shows it and N1
   is shown.
2. **Given** exactly "0" typed in any of the four fields, **When** the typing ends, **Then** 0 (no limit) is stored as today.
3. **Given** "00" or "0.0" typed, **When** the typing ends, **Then** nothing is stored and N1 is shown.

---

### User Story 3 - The person learns what to do (Priority: P2)

The notice names the field, says the typed text was not taken, the value that still holds, and that 0 means no limit.

**Acceptance Scenarios**:

1. **Given** N1 is shown for Max cost, **When** the person types "0.25" and ends the typing, **Then** N1 is gone and 0.25 is
   stored.

### Edge Cases

- An emptied field ("") keeps the stored value as today, now with N1 instead of silently.
- A field the person never touched is never refused (a button press with untouched fields works as today). A field whose text
  is still the field's own display of the stored value (for example "0.0000" or "5.0000" in Max cost) counts as untouched.
- A step by an arrow key or the spin buttons stores at once as today (MG-4396 `stepIsStoredAtOnce`): it never leaves an
  unfinished text.
- A text above the range (for example "99999999" requests) is refused, not clamped to the maximum.
- The decimal separator follows the field's language (comma in some languages); "0," is unfinished exactly like "0.".
- Another program, a message box or an opened list in front of the field does not end the typing (unchanged MG-4396 rule).
- Two fields unfinished at one button press: one N1 line per field, the action does not go ahead.
- A stored value changed by another program meanwhile (MG-4318) is the value kept and shown.
- More decimals than the cost field shows ("0.25001") is refused, not rounded.
- Closing the window or page with an unfinished text stores nothing and asks nothing.
- A refused text is never stored and never written to a log or the settings; it appears only in N1 on the page.

## Requirements *(mandatory)*

### Functional Requirements

Owner texts: every new sentence a person sees is marked **(owner wording)** and listed in "Owner texts". No text sent to
a provider changes.

- **FR-001**: A typed text in a "0 = no limit" field MUST be stored only when it is a finished number (Clarifications, first
  answer) within the field's range. Given "0." (or any listed unfinished text) in Max cost, When the typing ends by Enter, Tab,
  a click on another field or a button press, Then the stored limit is unchanged.
  Planted fault P1: let the field take an unfinished text as its number again (today's behaviour) → new test
  `halfTypedNeverStored` (tests/gui/test_mg4692_half_typed_limit.cpp) red.
- **FR-002**: A typed zero MUST mean "no limit" only when the text is exactly "0". Given "0.0", "00" or ".0", When the typing
  ends, Then nothing is stored and N1 is shown; Given "0", When the typing ends, Then 0 is stored.
  Planted fault P2: accept any text whose value is zero → new test `onlyPlainZeroIsNoLimit` red.
- **FR-003**: A button action of the Provider studio ("Use these limits", "Check status", batch offer, send, collect) MUST NOT
  go ahead while any "0 = no limit" field holds an unfinished text. Given "0." in Max cost and a stored limit of 0, When the
  person presses a batch send, Then no request is sent (the mock adapter counts 0 requests), nothing is confirmed and N1 is
  shown. Planted fault P3: keep the old value and let the action go ahead → new test `buttonRefusedWhileUnfinished` red.
- **FR-004**: When a typed text is refused, the field MUST show the stored value again and the page MUST show N1 for that
  field **(owner wording)**, also as the note's accessible description, with the keyboard focus left in that field; N1 goes
  away when a finished number is stored in that field. The refused text MUST NOT be stored or written to any log or settings
  key; N1 on the page is its only trace. Given "-" typed, When Tab is
  pressed, Then the field shows the stored value, N1 names the field and the settings hold no trace of "-". Planted fault P4: refuse silently (no N1) → new test
  `refusalIsNamed` red.
- **FR-005**: FR-001..FR-004 MUST hold for all four fields: Provider studio Max requests, Max tokens, Max cost and the
  provider panel's Requests/session. Given each field and each listed unfinished text, When the typing ends, Then the stored
  settings are unchanged. Planted fault P5: apply the rule to Max cost only → new test `everyNoLimitFieldRefuses` red.
- **FR-006**: The existing MG-4396 and MG-4318 behaviour MUST stay: a finished number is stored when typing ends, a step is
  stored at once, a value typed again is stored again. Given the MG-4396 and MG-4318 tests, When they run, Then they pass
  unchanged. Planted fault P6: store on every key press → the existing `costTypedKeyByKey` red.
- **FR-007**: No refusal MAY send, resend or queue a request, and no limit MAY be stored as 0 from a refused text: Given every
  planted case of FR-001..FR-005, When the case ends, Then the mock adapter's request count is 0 and no stored limit changed
  to 0. Planted fault P7: send after the refusal → `buttonRefusedWhileUnfinished` red.

### Owner texts

- **N1 (owner wording)**: "Not taken: \"%1\" is not a finished number for %2. The limit stays %3. Type 0 for no limit."
  (%1 the typed text, %2 the field's label, %3 the stored value, "no limit" when it is 0.)

### Key Entities

- **Finished number**: a typed text that is a plain number within the field's range (Clarifications).
- **"0 = no limit" field**: one of the four limit fields named in FR-005.
- **Field's own display**: the text a field shows for its stored value (Max cost shows 4 decimals, so "0.0000" for 0); it is
  not a typed text (Review answer 1).
- **Lost limit**: a Provider studio limit that could not be confirmed from the settings (MG-4379); it is listed as unconfirmed
  until the person presses "Use these limits" or types it again.
- **Ways to end typing**: Enter, Tab, a click on another field, a button press (on the provider panel: Review answer 2).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every pair of (4 fields) x (the 13 listed unfinished texts plus "0.0", "00", ".0") x (4 ways to end typing),
  the stored limit is unchanged: 0 of 256 cases change a stored limit.
- **SC-002**: In every planted case, 0 requests reach the mock adapter.
- **SC-003**: Typing exactly "0" stores no limit in all 4 fields (4 of 4).
- **SC-004**: All 7 planted faults turn at least one named test red; the existing MG-4396 and MG-4318 tests stay green.

Evidence: the red log of each plant and the green log are kept in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4692/` (outside the
repository); the batch gate's test-product log for `backlog.mg_4692.*` and the regression tests is the record.

## Assumptions

- The tests use the studio window offscreen with invented keys and a mock adapter behind the real provider chain
  (`tests/support/studio_accounts.h`), settings in a temporary folder; no provider call and no network.
- The decimal separator of the test language is "."; one case runs a comma language.
- Out of scope: the other number fields (per-request Max tokens, Timeout, retention), whose minimum is above 0 or which carry
  no money meaning; the MG-4318 "typed again" rule; CLI and MCP limits, which are not typed into a field.
- Qt-free core is untouched: the change lives in the studio window code.
- No provider is chosen, switched or fallen back to by this change: a refusal only stops the action; the provider in use and the
  offline default are unchanged (no silent switch, no resend).
