# Feature Specification: The tooltip of Offline says what is true (MG-4438)

**Feature Branch**: `feat/mg-4436-4438-shown-offline`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "The tooltip in the Models panel says what's true." Lead, 2026-12-23. Found while writing MG-4331: the guides were corrected, the program was
not.

**The gap today**: a person rests the pointer on **Offline** in the list of network modes and reads "Nothing leaves this computer, and work that is
already running is stopped." A song batch that was started from the command line goes on sending all the same. The tooltip of **Local only** says
that Claude Code is refused and stopped, and leaves out the same exception.

The page **What is sent and to whom** in the AI settings goes too far in the same way. When no AI provider is chosen it says "Nothing is sent: AI
requests are off, all composing runs offline on this computer.", "Offline: nothing leaves this computer." and "nobody; nothing leaves this computer.",
also while Claude Code is turned on (a reader's finding, 2026-12-23; the lead added it to this feature).

The page after this feature, when no AI provider is chosen:

- "Nothing is sent to an AI provider: none is chosen."
- "This page does not cover Claude Code or a song batch that was started from the command line; both send to Anthropic."
- "Offline: no AI provider is chosen, so none keeps anything."
- "Who controls what it keeps: nobody; nothing is sent to a provider."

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
- Q: Is a text of consent touched? → A: No. The page about what is sent informs; nobody agrees to it (FR-003).
- Q: Does the page about what is sent change for a chosen provider too? → A: No. There it names the receiver and makes no promise about the whole
  computer; the guide says for every case that the page describes the chosen provider only (FR-006, Assumptions).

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

### User Story 2 - A person who chose no AI provider reads what the page covers (Priority: P1)

A person opens the AI settings and reads **What is sent and to whom**. No AI provider is chosen. Claude Code may be turned on.

**Why this priority**: the page is where a person looks before they trust the program with their music.

**Independent Test**: choose **Offline** as AI provider in the Models panel and read the page in the AI settings.

**Acceptance Scenarios**:

1. **Given** no AI provider is chosen, **When** the person reads the page, **Then** it says that nothing is sent to an AI provider and that it does
   not cover Claude Code or a song batch from the command line, and nowhere that nothing leaves this computer.
2. **Given** a chosen AI provider, **When** the person reads the page, **Then** its text is the same as before.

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
- **FR-006**: Without a chosen AI provider the page **What is sent and to whom** MUST have the four texts above and MUST NOT say that nothing leaves
  this computer. With a chosen provider its text MUST stay.
- **FR-005**: The tests MUST contact no provider and start no real program.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 tooltips name the exception and the way to stop such a batch.
- **SC-002**: 0 tooltips of the list say "nothing leaves this computer".
- **SC-004**: 0 sentences on the page without a provider say "nothing leaves this computer"; 1 sentence names what the page does not cover.
- **SC-003**: Only texts change: what each mode and each choice of provider sends, stops or refuses is the same before and after. The
  page has texts of its own when no provider is chosen (FR-006).
- **SC-005**: 0 provider contacts and 0 real program starts in the tests (FR-005).

## Assumptions

- The lead named the tooltip of **Offline**. **Local only** leaves out the same exception, so it gets the same sentence; it is easy to take back.
- Other places that say "nothing leaves this computer" speak of one part that has no provider (built-in methods, the test provider, a provider that
  needs no consent). They are true and stay.
- With a chosen provider the page does not name Claude Code either. The guide says so; a page that also describes Claude Code would be a new feature.
- Which public page names this behaviour: the modes in `docs/guides/ai-composer.md` and `docs/guides/privacy-security.md` say it already since MG-4331.
  The part **What is sent and to whom** of `docs/guides/ai-composer.md` gets one sentence: the page describes the chosen AI provider only.
