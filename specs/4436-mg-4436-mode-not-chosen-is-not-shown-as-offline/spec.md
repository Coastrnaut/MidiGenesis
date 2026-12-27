# Feature Specification: A network mode that was not chosen is not shown as Offline (MG-4436)

**Feature Branch**: `feat/mg-4436-4438-shown-offline`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "As long as no mode has been chosen, the mode list must not show Offline but a value of its own (\"Not chosen yet\"), with the existing
note beside it; choosing Offline then really chooses it and stops everything, as today. Everywhere the studio names the mode it says the same."
Lead, 2026-12-23. "What the window shows has to be true."

**The gap today**: a new user opens the Models panel and reads **Offline (no network)** in the list **Network mode**. Nothing was chosen, and Claude
Code is not stopped. A note below the list says so (MG-4110), but the list itself, the sentence above it and some messages name a mode that nobody
chose. That Claude Code works before a choice is on purpose (MG-4104): it asks for consent and shows every send.

What the studio says before a choice, after this feature:

| Place | Before | After |
|---|---|---|
| List **Network mode** | "Offline (no network)" | "Not chosen yet" |
| Sentence above the list | "Networking is off unless you choose a mode. Remote providers must be ..." | "Until you choose a mode, no AI provider except Claude Code is contacted. Remote providers must be ..." |
| Why a local model or the Claude API can't be used | "networking is off (offline mode); ..." | "no network mode was chosen yet; ..." |
| Status of the local address | "Not contacted: networking is off until you choose a network mode." | "Not contacted: no network mode was chosen yet." |
| Refusal of an address | "networking is off (offline mode); choose a network mode in the Models panel" | "the network mode is Offline or was not chosen yet; choose a network mode in the Models panel" |
| A local model is used although no mode was agreed to | "the network mode is Offline and no other mode was agreed to; nothing was changed" | "the network mode is Offline or was not chosen yet, and no other mode was agreed to; nothing was changed" |
| A run that ends because hosts were changed before a choice | "Offline stopped the run; ..." | "The network settings changed while the run was going. ..." |

The note below the list and the line in the send window of Claude Code already say it and stay word for word.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Does anything change in what is sent, refused or stopped? → A: No. Before a choice Claude Code works and the other providers stay offline, as
  today (FR-005).
- Q: Can a person choose "Not chosen yet"? → A: No. It is what the list shows before a choice, not an entry. Nobody has to wonder what choosing it
  would do (FR-002).
- Q: What does the list show when a chosen mode can no longer be read? → A: **Offline**, because then everything in the studio is held back; that is
  the rule of MG-4379, and its note says so (FR-006).
- Q: Why does the refusal of an address name both cases? → A: The check that writes it knows only that nothing is allowed. One true sentence for both
  is better than a guess (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new user sees that no mode was chosen (Priority: P1)

A person who never chose a network mode opens the Models panel. The list says "Not chosen yet", and the note below says what that means.

**Why this priority**: a person who reads "Offline" believes that nothing is sent, and does not choose it.

**Independent Test**: start the studio with new settings and read the Models panel.

**Acceptance Scenarios**:

1. **Given** no mode was chosen, **When** the person opens the Models panel, **Then** the list shows "Not chosen yet", also to a screen reader, and
   the note is there.
2. **Given** no mode was chosen, **When** the person adds or removes a host or a server, or restarts the studio, **Then** the list still shows "Not
   chosen yet".
3. **Given** no mode was chosen, **When** a local model or the Claude API is asked for, **Then** the reason says that no network mode was chosen yet
   and does not name Offline as chosen.
4. **Given** no mode was chosen, **When** the person sends with Claude Code, **Then** it works as today and the send window says that the send goes
   online.

---

### User Story 2 - Choosing Offline really chooses it (Priority: P1)

The person opens the list and picks **Offline**. From then on it is shown and it holds, for Claude Code too.

**Why this priority**: the first choice must be one step and must be the truth afterwards.

**Independent Test**: pick each entry with new settings, then restart.

**Acceptance Scenarios**:

1. **Given** "Not chosen yet", **When** the person picks **Offline**, by mouse or by keyboard, **Then** the list shows **Offline**, it is stored, the
   note is gone and Claude Code is refused; the same after a restart.
2. **Given** "Not chosen yet", **When** the person picks another entry, **Then** that one is shown and stored.
3. **Given** a chosen mode, **When** the person opens the panel, **Then** everything is as before this feature.

### Edge Cases

- The person opens the list and closes it without a pick: still "Not chosen yet", nothing is stored.
- A second program stores a mode while the panel is open: the panel shows it at its next reading, as today.
- A mode that was chosen and can no longer be read: **Offline**, with the note of MG-4379.
- The button **Open the network mode setting** leads to the list as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While no network mode was chosen, the list **Network mode** MUST show "Not chosen yet" and MUST NOT show **Offline**.
- **FR-002**: "Not chosen yet" MUST NOT be something a person can choose, and the three modes MUST keep their names, order and tooltips,
  except the tooltips of Offline and Local, which MG-4438 changes.
- **FR-003**: The first pick of any mode, **Offline** included, MUST store and show it.
- **FR-004**: Every text of the studio that names the network mode MUST be true before a choice; the texts are in the table above.
- **FR-005**: What is sent, refused or stopped in each mode, and before a choice, MUST NOT change.
- **FR-006**: A mode that was chosen and can no longer be read MUST NOT be shown as "Not chosen yet" (MG-4379).
- **FR-007**: A screen reader MUST be able to read "Not chosen yet" at the list.
- **FR-008**: The guides MUST say that the list shows "Not chosen yet" before a choice.
- **FR-009**: The tests MUST contact no provider and start no real program.

### Key Entities

- **Network mode**: Offline, Local only or Approved remote; or no choice yet. What is stored does not change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With new settings 0 texts of the Models panel say that the mode is Offline.
- **SC-002**: 3 of 3 modes can be chosen in one step from "Not chosen yet" and are shown after a restart.
- **SC-003**: 0 changes in what Claude Code and the other providers may do before and after a choice.
- **SC-004**: 0 provider contacts and 0 real program starts in the tests (FR-009).
- **SC-005**: docs/guides/privacy-security.md and docs/guides/ai-composer.md say that the list shows "Not chosen yet" before a choice (FR-008).

## Assumptions

- Decision of MG-4104 and MG-4110 kept: Claude Code works before a choice.
- MG-4379 is not merged here. It answers "was a mode chosen?" with yes when the chosen one was lost, so the list then shows Offline without a
  change in this feature.
- "Offline" in other texts (built-in methods, "Compose offline", the choice of no AI provider) does not name the network mode and stays.
- Reports and records of the studio do not name the network mode, except as a refusal code, and stay.
- Which public page names this behaviour: `docs/guides/privacy-security.md` ("How to stop") and `docs/guides/ai-composer.md` (network modes). Both change.
