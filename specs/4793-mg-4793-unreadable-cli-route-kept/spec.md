# Feature Specification: Claude Code stays off while its settings file cannot be read

**Feature Branch**: `feat/mg-4790-unreadable-files-kept` (id MG-4793, spec folder `specs/4793-mg-4793-unreadable-cli-route-kept`)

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
- Q: May the Claude API take over while Claude Code's file cannot be read? → A: No, unless the file itself still says that Claude Code is off. The person may have chosen Claude Code, and a silent switch is forbidden.
- Q: The person presses Apply just after the file was repaired. The fields still show default values. → A: Nothing is saved. The stored values are shown and the person presses Apply again.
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

### User Story 3 - Another program writes the file while mine is open (Priority: P2)

**Independent Test**: write a file of a newer version while the route is open; send and change a setting.

**Acceptance Scenarios**:

1. **Given** Claude Code on and a second program that writes a file this version cannot read, **When** the person sends, **Then**
   nothing is started, because the call could not be counted, and the file keeps its bytes.

### Edge Cases

- No file (first start): Claude Code is off, nothing is said, as today.
- A readable file: read and written byte for byte as today.
- A cap without a count: unreadable, because a cap means nothing without its count.
- A stored consent without a "withdrawn" value: it does not count, and the next send asks again.
- The found Claude program changes while the file cannot be read: it is used for this window only and not saved.
- Two versions that can both read the file and overwrite each other's copy: MG-4321, not here.

## Requirements *(mandatory)*

### Functional Requirements

Sentences a person sees are marked **(waits for the owner's yes)** and listed under Owner texts.

- **FR-001**: A settings file MUST count as unreadable when it cannot be opened, is not whole, was written by a newer version, or
  holds a value of a wrong kind, an unknown proof run, a limit that is not allowed, or a cap without its count. Plant P2: drop the
  check of single values → test red.
- **FR-002**: While the file is unreadable, Claude Code MUST be off, and turning it on or off, applying settings, recording or
  withdrawing a consent, preparing and sending MUST be refused with the code `cli.settings.unreadable`. Plant P1: today's code,
  where the error is ignored → test red.
- **FR-003**: An unreadable file MUST NOT be written, renamed or deleted by the program. Plant P3: drop the look before writing →
  test red.
- **FR-004**: Before each of these actions the program MUST read the file again. A repaired or renamed file counts at once, without
  a restart.
- **FR-005**: Settings that were shown while the file was unreadable MUST NOT be saved into a repaired file; the refusal is
  `cli.settings.read_again` (T4). Plant P6: drop this refusal → test red.
- **FR-006**: A send whose call cannot be counted because the file became unreadable MUST NOT start.
- **FR-007**: The message MUST name the file's full path, the reason and what the person can do (T1 to T3). It MUST appear as a
  notification at the start, in the Claude Code settings, and in the refusals of Create, of a send and of a song batch.
  Plant P4: drop the notification at the start → test red.
- **FR-008**: While the file is unreadable and does not say "off", the Claude API MUST NOT take Claude Code's place.
  Plant P5: ask only whether Claude Code is on → test red.
- **FR-009**: A stored consent MUST count only when it says "not withdrawn".
- **FR-010**: A readable file MUST be handled as today, with the same bytes written. The existing Claude Code tests stay unchanged
  and green.

### Key Entities

- **Claude Code settings file**: `claude-cli/cli-route.json` in the studio's data folder.

## Owner texts (each waits for the owner's yes)

- T1: "Claude Code stays off: its settings file <path> can't be read (<reason>). The file was not changed."
- T2, reasons: "it can't be opened", "it is damaged", "a newer version of MidiGenesis wrote it", "this version does not know the
  value of <name>", or the existing sentence about the limit that is not allowed.
- T3: "Open it with the MidiGenesis version that wrote it or put back a copy, then turn Claude Code on again. To start with new
  settings, rename the file: your call cap is then gone and the call count starts at 0."
- T4: "Claude Code's settings can be read again and are shown now. Nothing was changed; check them and press Apply again."
- T5, added to T1 to T3 when a send was stopped: "Nothing was started."

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all 8 unreadable cases of the test, 0 programs are started and 0 bytes of the file change.
- **SC-002**: A used-up cap still refuses the next call after the file is back.
- **SC-003**: The person sees the file's path and the reason in 100% of the refusals and once at the start.
- **SC-004**: The existing Claude Code tests pass unchanged.

## Assumptions

- Nothing is sent and no provider is contacted by this feature. No key or consent text is shown or logged; the message holds only a
  path on this computer and the name of a setting.
- MG-4833 builds on this feature and adds the case of a settings file that is gone although other records show that it existed.
- An older MidiGenesis that is already installed keeps today's behaviour.
