# Feature Specification: MG-2808 Free space and last saved on the studio status bar

**Feature Branch**: `feat/r7-g026-workspace`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "Additions to MG-335: the studio shows the song workspace's free space and last-saved time and warns when free space is below the margin."

## Context

MG-335 gives the song workspace a health report (free space against a 64 MiB margin, the newest saved version) and a
write guard that refuses a save when space is short. The studio shows none of it: the musician learns that space ran out
only when a save fails. This feature shows the free space and the time of the last saved version on the status bar and
warns before the guard refuses.

## Clarifications

### Session 2026-12-21

- Q: Which margin does the warning use? → A: The workspace health margin of MG-335 (`kDefaultMinFreeBytes`, 64 MiB), the same the write guard refuses below; the warning is shown when free space is strictly below it.
- Q: How often is the low-space warning posted to the status message? → A: Once each time the space goes from not low (or unknown) to low; it stays in the status label while low.
- Q: Where does the free space come from? → A: The drive of the song workspace folder, read by the studio at refresh; reading it writes nothing. Tests inject the figure.
- Q: Which time is "last saved"? → A: The newest committed version of the song workspace (its sequence and commit time), the same version the save badge names.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See space and last save at a glance (Priority: P1)

With a song workspace open, the status bar shows "Space: 12.4 GB free, last saved 14:03 (version 7)". The musician can
Tab to it and a screen reader reads the same facts.

**Why this priority**: the ledger acceptance (AC-1, display part).

**Independent Test**: open a song workspace with a known free space and one saved version; the status text, accessible
name and keyboard focus match.

**Acceptance Scenarios**:

1. **Given** an attached song workspace with 12.4 GB free and version 7 saved at 14:03 local time, **When** the window
   shows, **Then** the status reads "Space: 12.4 GB free, last saved 14:03 (version 7)".
2. **Given** a new edit is saved as version 8, **When** the save completes, **Then** the status names version 8 and its time.
3. **Given** no song workspace (a legacy file), **When** the window shows, **Then** the status is hidden.
4. **Given** the free space cannot be read, **When** the status is shown, **Then** it reads "Space: free space unknown, ...".

---

### User Story 2 - Warned before space runs out (Priority: P1)

When the free space falls below the margin, the status says so in words and explains that new saves will be refused
until space is freed; the warning also reaches the status message once.

**Why this priority**: the ledger acceptance (AC-1, warning part).

**Independent Test**: inject a free space under the margin; the status starts with "Low space:", names the margin and the
action; above the margin it does not.

**Acceptance Scenarios**:

1. **Given** 40 MB free and a 64 MiB margin, **When** the status refreshes, **Then** it reads "Low space: 40.0 MB free (needs
   64.0 MiB); saving will stop until space is freed. Last saved ..." and the status message shows the warning once.
2. **Given** space returns above the margin, **When** the status refreshes, **Then** the warning text is gone.
3. **Given** free space exactly at the margin, **When** the status refreshes, **Then** there is no warning (the guard
   refuses only below the margin).

### Edge Cases

- No saved version yet: "nothing saved yet" in place of the time.
- The status refreshes on every save state change and every 60 seconds (free space changes without the studio).
- Read-only workspace: the same facts; the warning text is unchanged (the musician still needs space for later saves).
- The text never relies on colour; the warning words carry the meaning.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With an attached song workspace the status bar MUST show the free space of the workspace's drive and the
  time and number of the newest saved version.
- **FR-002**: Below the write guard's margin (default 64 MiB) the status MUST warn in words, naming the margin and that
  saving will stop until space is freed, and post that warning to the status message once per crossing.
- **FR-003**: Unknown free space and no saved version MUST be stated, never shown as zero.
- **FR-004**: The status MUST be reachable with Tab, have an accessible name with the same facts, add no Alt shortcut and
  be hidden without a song workspace.
- **FR-005**: The status MUST refresh on every save state change and at least once a minute.
- **FR-006**: Reading the facts MUST never write to the workspace.

### Key Entities

- **Storage status**: free bytes (or unknown), margin, last saved version and time (or none), low flag, text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For an injected free space and saved version, the status text equals the expected sentence (1 of 1).
- **SC-002**: Below the margin the warning appears; at or above it, it does not (both cases checked).
- **SC-003**: Planted fault: comparing with the wrong margin, or omitting the warning, fails the test.

## Assumptions

- Sizes use decimal GB (at or above 1 GB) or MB for free space, with one decimal, and MiB with one decimal for the margin as MG-335 states it ("64 MiB").
- Times are local "HH:mm" when the version is from today, else "yyyy-MM-dd HH:mm".
- The status sits on the status bar beside the save badge and backup status, like them (Tab focus, no shortcut).
