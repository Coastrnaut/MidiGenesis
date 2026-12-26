# Feature Specification: The originality check searches every voice on every route (MG-4007)

**Feature Branch**: `feat/mg-5009-originality-nothing-compared` (with MG-5009 and MG-4009)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4007: "The originality check can search every voice from MCP and in the export bundle, and always names its mode."

## What happens today

Read on this branch after MG-4009, not run:

- The check has three modes: *Top line*, *Every voice* and *All tracks together*. The command and the page "Originality" offer all three.
- The assistant tool `score.screen` has no field for a mode and always searches the top line. It also cuts each **reference** to its top line first, so
  passing a mode on would not be enough: a copied inner voice of a reference in chords would still be lost.
- The exported folder always gets the check in Top line, whatever the page shows. The window can say "hit" and the delivered file "clear".
- On the project's own test pairs (planted synthetic pairs, not real music) Top line misses 100 of 160 copies and All tracks together 20 of 160.
- Every report already names its mode.

## Clarifications

### Session 2026-12-26

Nobody was asked; these are defaults that can be changed.

- Q: Which mode does the window's export use when the choice changed after the last run? → A: The one that is chosen when the person exports. The file
  names it, and the page already shows it.
- Q: Do the export commands get a choice of the mode too? → A: No. This feature covers the assistant tool and the window; the commands keep Top line.
- Q: Is a reference in chords one track or many? → A: One track with all its notes. Its form for the assistant has no tracks.
- Q: Do the three choices of the page keep their names? → A: Yes. New names are MG-4008.
- Q: With what are the bytes of a call without a mode compared? → A: With a call that names `top`, and with an expected result that the test states.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant finds a copied inner voice (Priority: P1)

An assistant asks for the check with a mode, and a tune hidden under a higher voice is found.

**Why this priority**: a missed copy is the fault that this check must not have.

**Independent Test**: one song with a high repeated note above a known line, and that line as the reference.

**Acceptance Scenarios**:

1. **Given** a song that holds C6 eight times above C5 D5 E5 F5 G5 A5 G5 E5 in quarter notes and a reference of these eight notes, **When** the check is asked for
   without a mode, **Then** the result is "clear"; **When** it is asked for with all tracks together, **Then** the result is "hit".
2. **Given** a reference in chords whose lowest voice is the tune of the song, **When** the check runs with every voice or with all tracks together,
   **Then** the result is "hit".
3. **Given** a mode that doesn't exist, **When** the check is asked for, **Then** the call is refused with the name of the field, and nothing is screened. The published form of
   the call lists the three modes.

---

### User Story 2 - The exported file says what the window said (Priority: P1)

A person chooses All tracks together, reads "hit" and exports the song.

**Why this priority**: the file is given to others.

**Independent Test**: the song of story 1 in the window, checked and exported.

**Acceptance Scenarios**:

1. **Given** the page "Originality" with All tracks together chosen, **When** the person runs the check and exports, **Then** the file holds the same report as the page
   and names the mode.
2. **Given** the choice was changed after the last run, **When** the person exports, **Then** the file uses the mode that is chosen now.

---

### User Story 3 - Everything else stays (Priority: P1)

**Why this priority**: other callers have stored results.

**Independent Test**: both routes without a mode.

**Acceptance Scenarios**:

1. **Given** a call or an export without a mode, **When** it runs, **Then** the bytes are those of Top line, as after MG-5009 and MG-4009.

### Edge Cases

- A reference in chords without a mode: only its top line is compared, as today.
- A reference with a refused grid (MG-4009): refused with its label in every mode.
- The page without references: the exported file says "not screened" and names the chosen mode.
- The other makers of an exported folder (the commands) have no choice of a mode; they get Top line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The assistant tool MUST take an optional mode: `top`, `all_voice` or `combined`. Every other value MUST be refused with the
  name of the field, and nothing is screened. The published form of the call MUST list the three.
- **FR-002**: In `all_voice` and `combined` every note of a given reference MUST be searched, also notes below its top line.
- **FR-003**: The export MUST take a mode and write the report of that mode, which names it.
- **FR-004**: The window's export MUST use the mode that is chosen on the page "Originality" at that moment.
- **FR-005**: Without a mode both routes MUST use `top`. For callers other than the window the bytes MUST be those after MG-5009 and MG-4009.
- **FR-006**: The published result form of the tool MUST list the mode with its three words, the error rates and all five results of MG-5009.
- **FR-007**: The error numbers MUST always stand with the note that they come from planted synthetic pairs and not from real music.
- **FR-008**: The page MUST NOT say any more that the export always uses Top line.

### Visible wording (for the owner, not approved)

- Page: "The bundle export writes originality_screen.json with the same references, in the mode chosen here."
- Tool, field `mode`, read by an AI. The field has no text on this branch and can't join without one; the proposal is on the branch
  `feat/mg-5009-wording`: "which notes are searched: top = the highest line of each pitched track (default); all_voice = also every voice line; combined
  = all tracks read together, also inner voices".
- Tool, its own sentence, read by an AI. It isn't changed on this branch; the proposal is on `feat/mg-5009-wording` and waits for the owner. Proposed in place of "and outcome hit or clear": "and the
  outcome: hit, clear (every reference was compared), not_all_compared, not_compared or not_screened. mode top searches only the highest line of each
  pitched track; all_voice and combined also search inner voices. Drums are never searched."

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The copied inner voice is found in 2 of 2 cases (in the song, in the reference) with a mode, and in 0 of 2 without one.
- **SC-002**: For the three modes, 3 of 3 exported files hold the report of the page, byte for byte.
- **SC-003**: Without a mode, 2 of 2 routes give the bytes of a call that names `top`.
- **SC-004**: 100% of the reports name their mode, and none shows an error number without its note.

## Planted faults

| Point | Fault put back | Must turn red |
|---|---|---|
| FR-001 | the mode is accepted and ignored | mcp.screen_mode |
| FR-001 | the form of the call accepts any word | mcp.screen_mode |
| FR-002 | only the top line of the reference is kept | mcp.screen_mode |
| FR-006 | the result form doesn't list the mode | mcp.screen_mode |
| FR-005 | the tool's default is `combined` | mcp.screen_mode |
| FR-003 | the export doesn't pass the mode on | export.bundle_screen_mode |
| FR-005 | the export's default is `combined` | export.bundle_screen_mode |
| FR-004 | the window's file stays on Top line | backlog.mg4007.window_export_mode |
| FR-008 | the page still says "always in the mode Top line" | backlog.mg4007.window_export_mode |
| FR-007 | the note beside the error numbers is left out | mcp.screen_mode |

## Assumptions

- The window's first choice stays Top line; changing it is MG-4008, which comes after this feature.
- Joins together with MG-5009 and MG-4009, and only with the owner's yes to the tool's sentence and to the texts of `mode` and `ppq`, because an AI
  reads them.
- When a reference states no version, the report gives a checksum of its top line. Two references that differ only in inner voices get the same one. This is so
  today for song files too and isn't changed here.
- The ledger asks for a comparison with stored output. The tests compare with a call that names `top` and state the expected result; a stored report
  would have to be renewed with every version of the check.
