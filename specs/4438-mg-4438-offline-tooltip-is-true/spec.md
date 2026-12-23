# Feature Specification: The tooltip of Offline says what is true (MG-4438)

**Feature Branch**: `feat/mg-4436-4438-shown-offline`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "The tooltip in the Models panel says what's true." Lead, 2026-12-23. Found while writing MG-4331: the guides were corrected, the program was
not.

**The gap today**: a person rests the pointer on **Offline** in the list of network modes and reads "Nothing leaves this computer, and work that is
already running is stopped." A song batch that was started from the command line goes on sending all the same. The tooltip of **Local only** says
that Claude Code is refused and stopped, and leaves out the same exception.

The tooltips after this feature:

| Entry | Text |
|---|---|
| **Offline (no network)** | "The studio sends nothing, and work that is already running in it is stopped. A model on this computer can still be found when you look for it. A song batch that was started from the command line goes on sending to Anthropic; to stop it, run factory stop with its run folder." |
| **Local only (this machine)** | "Only a model on this computer or on an approved local server is used. Claude Code is refused, and stopped when it is running, because it sends to Anthropic. A song batch that was started from the command line goes on sending to Anthropic; to stop it, run factory stop with its run folder." |

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Only the tooltip of **Offline**, or **Local only** too? → A: Both; the second leaves out the same exception (FR-001).
- Q: Does the tooltip name the way to stop such a batch? → A: Yes, `factory stop`, as in the guides (FR-004, SC-001).
- Q: Is a text of consent touched? → A: No. "Offline: nothing leaves this computer." on the page about what is sent speaks of the choice of no
  provider for a request, not of the network mode (FR-003, Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person who chooses a mode reads what it stops and what it does not (Priority: P1)

A person opens the list of network modes, rests the pointer on **Offline** or **Local only** and reads the truth before they choose.

**Why this priority**: the person decides here whether their music stays on this computer. A promise that goes too far breaks that trust.

**Independent Test**: open the list in the Models panel, rest the pointer on both entries and read the tooltips.

**Acceptance Scenarios**:

1. **Given** the open list of network modes, **When** the person rests the pointer on **Offline**, **Then** the tooltip says that the studio sends
   nothing and stops its running work, and does not say that nothing leaves this computer.
2. **Given** the same list, **When** the person rests the pointer on **Offline** or on **Local only**, **Then** the tooltip names the song batch from
   the command line that goes on, and how to stop it.

### Edge Cases

- A song batch that was started in the studio is stopped by both modes. The tooltips say "started from the command line", so it is not meant.
- After `factory stop` a song that has been sent already is finished; the guides describe this and the tooltip stays short.
- **Approved remote providers** has no tooltip today and gets none.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The two tooltips MUST have the texts of the table above.
- **FR-002**: No text in the list of network modes may say that nothing leaves this computer.
- **FR-003**: What each mode sends, stops or refuses MUST NOT change, in the studio and on the command line.
- **FR-004**: The tooltips MUST say the same as the guides about the song batch from the command line (MG-4331).
- **FR-005**: The tests MUST contact no provider and start no real program.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 tooltips name the exception and the way to stop such a batch.
- **SC-002**: 0 tooltips of the list say "nothing leaves this computer".
- **SC-003**: Only texts change: 0 changed conditions or calls in the program.

## Assumptions

- The lead named the tooltip of **Offline**. **Local only** leaves out the same exception, so it gets the same sentence; it is easy to take back.
- Other places that say "nothing leaves this computer" speak of one part that has no provider (built-in methods, a provider that needs no consent).
  They are true and stay.
- Which public page names this behaviour: `docs/guides/ai-composer.md` and `docs/guides/privacy-security.md`. Both say it already since MG-4331, so
  neither changes.
