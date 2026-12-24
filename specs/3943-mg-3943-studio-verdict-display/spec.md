# Feature Specification: The studio window shows the reasoning-setting verdict of the audit

**Feature Branch**: `feat/mg-3940-3946-studio-parts`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-3943 Studio: the audit verdict is shown in the studio window. The studio window shows the
audit verdict produced by the core (include/midigenesis/ai/audit.h; MG-2596 split from passed core work df571c84cd).
AC-1: the verdict and its reasons are shown for the open song | AC-2: no verdict shows 'not audited', never a pass |
AC-3: the text matches the core verdict; offscreen test."

## Clarifications

### Session 2026-12-22

Autonomous run (lead's standing rule: recommended option taken, recorded here, reversible).

- Q: How does the "unknown" line read when thinking was off and the server gave no breakdown? → A: "Reasoning setting:
  unknown. Thinking was off, and the local server did not report how many reasoning tokens it used." ("Thinking was
  off" replaces "Reasoning was off" in every line.)
- Q: Which call does the line describe when the window made several calls? → A: The last call made from the window
  (its last audit record); earlier calls stay in the audit file.
- Q: Where is the line placed? → A: Directly under the provider studio's "Last status check" line, so the call and its
  verdict are read together.

### Session 2026-12-23

Repair of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: Which scenario checks FR-006 (spoken text and description)? → A: User Story 1 scenario 5.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether the local model followed the reasoning setting (Priority: P1)

A musician uses a local model with a reasoning setting (thinking off, or low, medium, high). Some local servers ignore
the setting. MG-2596 made the audit record of each call carry a verdict from the server's own report: honoured, ignored
or unknown. The studio window now shows that verdict for the last call made from it, with the reasons in words (the
setting handed over and what the server reported).

**Why this priority**: the verdict exists only inside the audit file today; the musician working in the window cannot
see it.

**Independent Test**: Plant audit records with each verdict and read the verdict line; run the provider studio check
against a planted local stand-in that reports reasoning tokens and read the line.

**Acceptance Scenarios**:

1. **Given** a call with thinking off whose reply reported 0 reasoning tokens, **When** the verdict line is shown,
   **Then** it reads "Reasoning setting: honoured. Thinking was off and the local server reported 0 reasoning tokens."
2. **Given** a call with thinking off whose reply reported 812 reasoning tokens, **When** the line is shown, **Then** it
   reads "Reasoning setting: ignored. Thinking was off, but the local server reported 812 reasoning tokens."
3. **Given** a call with reasoning high whose reply reported 512 reasoning tokens, **When** the line is shown, **Then** it
   reads "Reasoning setting: honoured. Reasoning was high and the local server reported 512 reasoning tokens."
4. **Given** a call with a reasoning setting whose reply gave no reasoning breakdown, **When** the line is shown, **Then**
   it reads "Reasoning setting: unknown. Reasoning was <setting>, and the local server did not report how many reasoning
   tokens it used." (with thinking off: "Thinking was off, and ...").
5. **Given** the line shows a verdict, **When** assistive technology reads it, **Then** the whole line is spoken and
   its description is 'Reasoning setting verdict'.

---

### User Story 2 - No verdict is never shown as a pass (Priority: P1)

When the last call carried no reasoning setting (a Claude call, a mock, or no setting chosen) or no call was made yet,
the line says "not audited", never "honoured".

**Why this priority**: ledger AC-2.

**Independent Test**: A record with no verdict, and a window where no call was made.

**Acceptance Scenarios**:

1. **Given** no call has been made from the window, **When** it opens, **Then** the line reads "Reasoning setting: not
   audited. No call has been made from this window yet."
2. **Given** the last call handed no reasoning setting to a local server, **When** the line is shown, **Then** it reads
   "Reasoning setting: not audited. This call handed no reasoning setting to a local server."

---

### User Story 3 - The words follow the core verdict exactly (Priority: P2)

The verdict word shown is the core's verdict for the same record, never recomputed differently by the window.

**Independent Test**: For every combination of setting (off, low, medium, high, none) and report (none, 0, above 0), the
shown verdict word equals the core verdict.

**Acceptance Scenarios**:

1. **Given** each of the 15 combinations, **When** the line is built, **Then** its verdict word is the record's verdict
   ("" shown as "not audited"), and an unknown verdict never reads as honoured.

### Edge Cases

- A call that failed after the reply arrived still has its record; its verdict is shown like any other.
- A call that failed before any reply has no breakdown: unknown when a setting was handed over, otherwise not audited.
- A reasoning setting other than off, low, medium or high (a future value): shown as "Reasoning was <value>", verdict
  unknown, as the core decides.
- A call refused before it reached the audit (for example consent not given) writes no record; the line stays as it was.
- A record whose verdict is honoured or ignored but which carries no reasoning breakdown (for example one read back from a
  saved file, where the breakdown flag is not kept): the reasons say "the record does not say what the local server
  reported" instead of inventing a count.
- The line names the setting and a token count only; it never shows reasoning text, prompt text or a key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The provider studio of the studio window MUST show a line "Reasoning setting: <verdict>. <reasons>" for the
  last call made from it, read from that call's audit record, directly under the "Last status check" line.
- **FR-002**: The verdict word MUST be the record's core verdict (honoured, ignored, unknown); an empty verdict MUST read
  "not audited".
- **FR-003**: The reasons MUST follow the wording of the acceptance scenarios: the setting handed over ("Thinking was off"
  or "Reasoning was <setting>") and the reported reasoning tokens, or that the server did not report them.
- **FR-004**: For honoured with reasoning low, medium or high, and for unknown with a reported 0, the reasons MUST say what
  was reported; an unknown verdict with a report of 0 tokens reads "Reasoning was <setting> and the local server reported
  0 reasoning tokens, which does not show whether the setting was followed."
- **FR-005**: Before any call the line MUST read "Reasoning setting: not audited. No call has been made from this window
  yet."
- **FR-006**: The line MUST be text (never colour alone), readable by assistive technology (its text is what is spoken, "Reasoning setting
  verdict" is its description, MG-529 FR-004) and updated after every call, successful or failed.
- **FR-007**: The line MUST show no reasoning text, prompt or answer text, key or credential; only the setting, the
  verdict word and a token count.
- **FR-008**: Showing the line MUST make no request; it reads the record the call already wrote.
- **FR-009**: When the record's verdict is honoured or ignored but the record carries no reasoning breakdown, the reasons
  MUST read "<Thinking was off / Reasoning was x>; the record does not say what the local server reported." and the
  verdict word stays the record's.

### Key Entities

- **Audit record**: one per call; carries the reasoning setting handed over, the usage report (reasoning tokens and
  whether a breakdown was reported) and the core verdict.
- **Verdict line**: the text shown for the last record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all 15 combinations of setting and report the shown verdict word equals the core verdict (15 of 15),
  and no empty or unknown verdict is shown as honoured.
- **SC-002**: The four verdict wordings and both "not audited" wordings match the acceptance scenarios exactly.
- **SC-003**: A provider studio check against a local loopback stand-in (offscreen, fake token) changes the line from
  "No call has been made from this window yet" to the wording for that call's own audit record (a check hands no
  reasoning setting, so "This call handed no reasoning setting to a local server").
- **SC-004**: The existing provider studio checks pass unchanged.

## Assumptions

- "The open song" is the studio window's current session: the provider studio is where the window's provider calls are
  made and audited in memory with the verdict. The workspace audit log (MG-490) does not store the verdict; adding it
  there would be a core change and is out of scope (a later id may carry it).
- The core verdict and usage fields (MG-2596, MG-1293) are used as they are.
