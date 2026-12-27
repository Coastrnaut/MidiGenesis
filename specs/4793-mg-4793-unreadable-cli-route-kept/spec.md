# Feature Specification: Claude Code stays off while its settings file cannot be read

**Feature Branch**: `feat/mg-4793-cli-route-kept` (id MG-4793, spec folder `specs/4793-mg-4793-unreadable-cli-route-kept`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4793: "While cli-route.json cannot be read, Claude Code cannot be turned on and nothing overwrites the file; the
message names the file and what the person can do." Sources: reading reports SWEEP-K, finding K-4 (money), and SWEEP-S, finding
S-3 (single fields), with the lead's ruling 294.

## Background (facts at 9c3edf840f)

- `cli-route.json` keeps what the person set for Claude Code: on or off, the model, the pause limit, their own cap on calls, the
  number of calls started, the consents and a log of changes.
- The studio ignores the error when it cannot read the file (`src/gui/ai_connection_wiring.cpp:195`). Claude Code is then off, and
  nobody is told.
- When the person turns Claude Code on again, the default values are written over the file (`src/qt/cli_studio_route.cpp:180-209`):
  no cap, 0 calls started, no consents, no log.
- One damaged value is worse, because the file as a whole still reads (`src/qt/cli_studio_route.cpp:164-176`): a cap that is not a
  number means "no cap", a count that is missing or not a number means 0 calls, an unknown proof run means "none", and a
  "withdrawn" that is not true or false means that the consent still holds.
- Only the studio's Claude Code route writes this file. The batch commands use the same route without a settings file and never
  write one (`src/cli_ws/factory_host.cpp:95,129,207`).

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Is the unreadable file set aside and a new one started, as for recovery files? → A: No. The cap and the count guard money, so a new file must be the person's own decision: they rename the file. The program never does.
- Q: The person puts the file back while the studio is open. Must they restart? → A: No. Each of their actions in the Claude Code settings reads the file again first.
- Q: May the Claude API take over while Claude Code's file cannot be read? → A: No, unless a file of this version says that Claude Code is off and only another value is bad. "Off" in a newer version's file is not trusted: the setting counts as unknown and nothing is sent until the person chooses (lead's decision, 2026-12-25). The same holds for the offer of a model on this computer: the person is asked.
- Q: The person presses Apply just after the file was repaired. The fields still show default values. → A: Nothing is saved. The stored values are shown and the person presses Apply again.
- Q: The file is put back, or an older copy, while the window is open. Which count holds? → A: The higher one. The file is read again before a send and right before the start, and the count written is never lower than the one in the file or in the window.
- Q: A value that guards money is missing from the file. → A: The file is unreadable and the message names the value (ruling 294: never guessed).
- Q: Is a missing file unreadable? → A: Not here. It is the first start, or the person renamed it. A file that is gone although other records show that it existed belongs to MG-4833.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My call cap survives a file that cannot be read (Priority: P1)

The person set a cap of 5 calls and used them. A newer MidiGenesis, or damage, leaves a settings file that this version cannot
read. Claude Code stays off. The person is told which file it is and what they can do. After they put the file back, the cap and
the count hold again, and the sixth call is refused.

**Why this priority**: today turning Claude Code on removes the cap and sets the count to 0, so calls that cost money go out.

**Independent Test**: use up a cap, make the file unreadable, start again, try every setting and a send, compare the bytes, put the
file back and send.

**Acceptance Scenarios**:

1. **Given** a settings file of a newer version, a cut-off one, or one with a value that is not allowed, **When** the person turns
   Claude Code on or off, applies settings, gives or withdraws a consent, or sends, **Then** each is refused with the file's full
   path, no program is started, and the file keeps its bytes.
2. **Given** a cap that is used up and scenario 1, **When** the person puts the readable file back, **Then** the next call is
   refused because of the cap.
3. **Given** scenario 1, **When** the person renames the file and turns Claude Code on, **Then** it starts with new settings, and
   the renamed file is untouched.
4. **Given** a file that was just repaired, **When** the person presses Apply, **Then** nothing is saved, and the stored values are
   shown.

### User Story 2 - I am told, and no other AI takes over (Priority: P1)

The person had chosen Claude Code. At the start they see that it stays off and why. Create does not send through the Claude API.

**Independent Test**: start a window with an unreadable file; read the notifications, the Claude Code settings and the chosen AI.

**Acceptance Scenarios**:

1. **Given** an unreadable file, **When** the studio starts, **Then** a notification names the file, the reason and the ways out.
2. **Given** an unreadable file, **When** the person opens the Claude Code settings, **Then** the check box is off, the reason is
   shown, and the check box does not stay on when it is pressed.
3. **Given** an unreadable file that does not say "off", **When** the person asks the AI for something, **Then** nothing is sent
   through the Claude API, and the refusal gives the reason.
4. **Given** a newer version's file that says "off", **When** the person asks the AI for something, **Then** scenario 3 holds too.
5. **Given** an unreadable file and no chosen network mode, **When** a model on this computer is offered, **Then** the person is
   asked which one they want, as when Claude Code is on.

### User Story 3 - Another program writes the file while mine is open (Priority: P2)

**Independent Test**: write a file of a newer version while the route is open; send and change a setting.

**Acceptance Scenarios**:

1. **Given** Claude Code on and a second program that writes a file this version cannot read, **When** the person sends, **Then**
   nothing is started, because the call could not be counted, and the file keeps its bytes.
2. **Given** a window that counted 1 of 5 calls, **When** a file with 5 of 5 calls is put in place and the person sends, with or
   without a refused send before, **Then** the send is refused because of the cap and the file keeps its bytes.
3. **Given** a window that counted 1 call, **When** an older copy with 0 calls is put in place and the person sends, **Then** the
   call is counted as the second.
4. **Given** a preview, **When** another program chooses another model and the person sends, **Then** nothing is started.

### Edge Cases

- No file (first start): Claude Code is off, nothing is said, as today.
- A readable file: read and written byte for byte as today.
- A file without its cap, count, proof run, pause limit or on/off value: unreadable. "No cap" is stored as an empty value, so a
  missing one was lost.
- A send stopped after its proof-run row was written: the row counts, which is the safe side.
- A stored consent without a "withdrawn" value: it does not count, and the next send asks again.
- The found Claude program changes while the file cannot be read: it is used for this window only and not saved.
- Two versions that can both read the file and overwrite each other's copy: MG-4321, not here.

## Requirements *(mandatory)*

### Functional Requirements

Sentences a person sees are marked **(waits for the owner's yes)** and listed under Owner texts.

- **FR-001**: A settings file MUST count as unreadable when it cannot be opened, is not whole, was written by a newer version, or
  holds a value of a wrong kind, an unknown proof run or a limit that is not allowed, or when the cap, the count of calls, the proof
  run, the pause limit or the on/off value is missing. Plant P2: drop the check of single values → test red. Plant P8: drop the
  check for missing values → test red.
- **FR-002**: While the file is unreadable, Claude Code MUST be off, and turning it on or off, applying settings, recording or
  withdrawing a consent, preparing and sending MUST be refused with the code `cli.settings.unreadable`. Plant P1: today's code,
  where the error is ignored → test red.
- **FR-003**: An unreadable file MUST NOT be written, renamed or deleted by the program. Plant P1 covers it.
- **FR-004**: Before each of these actions the program MUST read the file again, and a send once more right before the start. A
  repaired file counts at once, without a restart; after a rename the person turns Claude Code on again. Plant P9: a send uses
  what the window remembers → test red.
- **FR-005**: Settings that were shown while the file was unreadable MUST NOT be saved into a repaired file; the refusal is
  `cli.settings.read_again` (T4). Plant P6: drop this refusal → test red.
- **FR-006**: A send whose call cannot be counted because the file became unreadable MUST NOT start. Plant P3: do not read
  the file again right before the start → test red.
- **FR-007**: The message MUST name the file's full path, the reason and what the person can do (T1 to T3). It MUST appear as a
  notification at the start, in the Claude Code settings, and in the refusals of Create, of a send and of a song batch.
  Plant P4: drop the notification at the start → test red.
- **FR-008**: While the file is unreadable, no other AI MUST take Claude Code's place without the person's choice: not the Claude API,
  and not a model on this computer. Only a file of this version that says "off" is an exception. Plant P5: ask only whether Claude
  Code is on → test red. Plant P10: trust "off" in a newer version's file → test red. Plant P11: the local offer asks only whether
  Claude Code is on → test red.
- **FR-009**: A stored consent MUST count only when it says "not withdrawn". Plant P12: take a missing answer as "not withdrawn" →
  test red.
- **FR-010**: A readable file MUST be handled as today, with the same bytes written. The existing Claude Code tests stay unchanged
  and green.
- **FR-011**: The stored count of calls MUST never go down: a write takes the higher of the file's and the window's count, and the
  cap is checked against it. Plant P7: take the file's count alone → test red.
- **FR-012**: A send MUST NOT start with another model than its preview showed (T7). Plant P13: drop this check → test red.

### Key Entities

- **Claude Code settings file**: `claude-cli/cli-route.json` in the studio's data folder.

## Owner texts (each waits for the owner's yes)

- T1: "Claude Code stays off: its settings file <path> can't be read (<reason>). The file was not changed."
- T2, reasons: "it can't be opened", "it is damaged", "a newer version of MidiGenesis wrote it", "this version does not know the
  value of <name>", "the value of <name> is missing", or the existing sentence about the limit that is not allowed.
- T3, first sentence by reason: cannot be opened: "Close other programs that may be using it and try again."; newer version: "Use
  the newer version, or put back a copy from this version."; all others: "Put back a copy of the file if you have one." Then
  always: "To start with new settings, rename the file: your call cap is then gone and the call count starts at 0."
- T4: "Claude Code's settings can be read again and are shown now. Nothing was changed; check them and press Apply again."
- T5, added to T1 to T3 when a send was stopped: "Nothing was started."
- T6, in the offer of a model on this computer: "You may have turned on Claude Code, which sends to Anthropic: its settings file
  can't be read. Which one do you want?"
- T7: "the Claude Code model in the settings is not the one the preview showed; nothing was started. Prepare the send again"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all 13 unreadable cases of the tests, 0 programs are started and 0 bytes of the file change.
- **SC-002**: A used-up cap still refuses the next call after the file is back.
- **SC-003**: The person sees the file's path and the reason in 100% of the refusals and once at the start.
- **SC-004**: The existing Claude Code tests pass unchanged.

## Assumptions

- Nothing is sent and no provider is contacted by this feature. No key or consent text is shown or logged; the message holds only a
  path on this computer and the name of a setting.
- MG-4833 builds on this feature and adds the case of a settings file that is gone although other records show that it existed.
- An older MidiGenesis that is already installed keeps today's behaviour.
