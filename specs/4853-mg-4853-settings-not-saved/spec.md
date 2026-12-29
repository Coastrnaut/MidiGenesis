# Feature Specification: Settings say when they were not saved

**Feature Branch**: `feat/mg-4858-4853-guards-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4853 (PRIVACY, MONEY, VALUE 4): "Network mode, cost and token limits, payload preview, allowed hosts and name sharing say when they weren't
saved, and a stricter value stays in force" (X-1).

**The gap in this version** (read in the code at 5403759da5): the pages for these settings write them and never ask whether the write worked. The page shows the
new value. After a restart the value stored before applies again, for example online instead of Offline, and nothing says so.

**Words**: *stored value* = what the next start reads. *Value in force* = what the running program uses. *Stricter* = lets out less, or costs less.

## Clarifications

### Session 2026-12-25

Answered with careful defaults by the builder (autonomous run); each can be changed by the owner.

- Q: One save holds several settings and fails; does each one count on its own? → A: Yes: each stricter one holds, each looser one has no effect.
- Q: What holds when the mode was never chosen and "Local only" can't be saved? → A: Offline, because "Local only" would open servers nobody recorded a choice for.
- Q: May an unsaved shorter retention time delete transcripts? → A: No. Nothing is deleted because of an unsaved value; an unsaved "Off" only stops new transcripts.
- Q: Does the program try again by itself to save? → A: No. The next change of the person on that page saves the stricter values too.
- Q: Does an unsaved value reach the command line? → A: No, that is another program; the message names the stored value it reads.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tightened setting that was not saved holds and says so (Priority: P1)

A person chooses Offline, lowers a limit or switches the payload preview on, while the settings cannot be written.

**Why this priority**: otherwise a later send goes out, or costs more, under a setting the person had tightened.

**Independent Test**: make the settings unwritable, choose Offline: the page says so, and nothing is contacted.

**Acceptance Scenarios**:

1. **Given** settings that refuse writes and a stored mode "Approved remote", **When** the person chooses Offline, **Then** the page says "Not saved: after a restart Approved remote applies again", and every request in this program is refused as offline.
2. **Given** the same and a stored cost limit of 20, **When** the person sets 5, **Then** the page names the cost limit, and 5 counts in every window until the program ends.
3. **Given** the same, **When** the person switches the payload preview on, removes an allowed host, or stops sharing the title or the track names, **Then** each is named and holds in this program.
4. **Given** one of these, **When** the settings can be written again and the person changes any setting of that page, **Then** the stricter value is stored with it and the message goes away.

### User Story 2 - A loosened setting that was not saved does not take effect (Priority: P1)

**Why this priority**: a permission that is not recorded is not a permission.

**Independent Test**: unwritable settings, raise a limit: the old limit counts and the page shows it.

**Acceptance Scenarios**:

1. **Given** settings that refuse writes, **When** the person raises or removes a limit, chooses a wider network mode, adds a host, switches the preview off, or shares names, **Then** the value in force stays, the page shows the value in force, and says that the change was not saved.
2. **Given** a limit that is not known (MG-4379), **When** the person confirms it and that cannot be saved, **Then** it stays not known and no paid request is sent.

### User Story 3 - Every other place that stores these settings (Priority: P2)

**Why this priority**: the same settings are written by the AI settings page, by connecting Claude or a local model, and by the parameter page.

**Independent Test**: each of these places with unwritable settings ends with a message, never with "saved".

**Acceptance Scenarios**:

1. **Given** unwritable settings, **When** the person changes something in AI settings, **Then** the page says "Not saved" and shows what is in force.
2. **Given** the same, **When** the person connects Claude or a local model, **Then** the connection fails with the reason and no network mode or host is opened.
3. **Given** the same and a key left in old settings, **When** the studio starts, **Then** the Models page says that the key could not be erased from them.

### User paths

```
PATH      window: Models page and Provider studio (offscreen), settings file set to read-only
INPUT     mode Offline (stored: Approved remote); cost limit 5 (stored: 20); preview on (stored: off)
SEES      "Not saved: ... after a restart Approved remote applies again", the same for the cost limit and the preview
STORED    the settings file is byte for byte as before
KILL      a new start with that file: Approved remote, 20, preview off, as the messages said
NOT       writable settings: stored, no message
TEST      gui.settings_not_saved
```

### Edge Cases

- No mode was chosen before: "Offline" or "Local only" that cannot be saved holds as Offline, because until a choice is stored Claude Code would still go online.
- The settings are damaged (MG-4379): unchanged; that message tells that changes are not kept.
- Transcript retention: "Off" holds (no new transcript is kept). A shorter time that was not saved does not take effect, and nothing is deleted because of an unsaved value.
- Another program changes the stored settings meanwhile: the stricter of the stored value and the value in force counts.
- Other values on the same page (model, address, prices) that were not saved: the stored value stays in use, and the page says that they were not kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each place that stores these settings MUST check whether they were stored: network mode, allowed hosts, approved local servers; provider choice, limits per request and per session, consent for servers on this computer, batch opt-in, key file and account; session limits, prices, sending without a price, sharing of title and track names, payload preview, transcript retention and the answers about deleting transcripts.
- **FR-002**: When they were not stored, the page MUST say "Not saved", name each protective setting that was changed, its stored value that applies after a restart, and the value in force until then.
- **FR-003**: A stricter value MUST stay in force in the whole running program, for every window and every request, until it is stored or the program ends.
- **FR-004**: A looser value MUST NOT take effect; the page MUST show the value in force.
- **FR-005**: A failed save MUST leave the stored settings as they were, and MUST NOT let a looser value be stored later without a new choice of the person.
- **FR-006**: A later save that works MUST store the stricter value too and end the message.
- **FR-007**: "Stricter" MUST mean: network mode Offline before Local only before Approved remote; a shorter list of hosts; a lower limit, where 0 is no limit; preview on; sharing off; no sending without a price; consent asked; batch route off; no key file; retention off.
- **FR-008**: Connecting Claude or a local model MUST fail with a reason when a setting could not be stored, and MUST NOT leave a wider permission in force.
- **FR-009**: When a key found in old settings could not be erased from them, the page MUST say so instead of reporting it as erased.
- **FR-010**: With settings that can be written nothing changes: the same values, no new message.

### Key Entities

- **Result of a save**: stored or not; for each changed protective setting its name, the value after a restart and the value in force.
- **Value in force**: kept in the running program only, per settings file.

## Success Criteria *(mandatory)*

- **SC-001**: With unwritable settings each protective setting of FR-001, tightened, is named in the message and holds: 0 requests go out against it.
- **SC-002**: With unwritable settings each of them, loosened, has no effect.
- **SC-003**: After a restart the values are those the message named, in every case.
- **SC-004**: With writable settings there is no message, and the stored values are as before this change.

## Assumptions

- The command line reads the stored values: an unsaved value of a running studio does not reach another program. The message says what is stored.
- The consent records have their own file and already say when they could not be written; the settings of the look, layout, sound and shortcuts guard nothing and are not part of this.
- The wording is a default for the owner to see.
