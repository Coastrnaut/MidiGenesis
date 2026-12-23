# Feature Specification: The guides name the batches that Offline doesn't stop (MG-4331)

**Feature Branch**: `feat/mg-4374-consent-texts`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "The guides say clearly that the studio's Offline and Local only don't stop song batches started from the command line. The behaviour
does not change: Music's running lanes depend on it." Ledger row MG-4331; the owner's yes of 2026-12-23, passed on by the lead.

**The gap today**: a person who chooses **Offline** reads in the guide that nothing leaves this computer. A song batch that was started from the
command line goes on sending all the same. One guide says so in one sentence, in a section about local servers; the places that explain
**Offline** and **Local only** don't.

The guides say it with this sentence:

> **Offline** and **Local only** in the studio do not stop a song batch that was started from the command line; it goes on sending to Anthropic. To
> stop it, run `factory stop` with its run folder.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: One sentence everywhere, or a wording for each guide? → A: The same sentence in all three, so that they can't drift apart (FR-001).
- Q: Does the sentence name a way to stop such a batch? → A: Yes, `factory stop`; the exception alone would leave the person without help (SC-004).
- Q: Does the tooltip in the program change? → A: No, texts of the guides only; it is reported (FR-005).
- Q: Does `studio critique` belong to the exception? → A: No. It follows a stored **Offline**, and its section says so (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person who wants to stop everything finds the exception (Priority: P1)

A person who reads what **Offline** or **Local only** does also reads what it doesn't do, and how to stop the rest.

**Why this priority**: the person chooses the mode to keep their music on the computer; a silent exception breaks that trust.

**Independent Test**: read each place of the guides that says what the two modes stop.

**Acceptance Scenarios**:

1. **Given** the guide to the AI composer, **When** the person reads what **Offline** and **Local only** do, **Then** the sentence stands right there.
2. **Given** the privacy guide, **When** the person reads how to stop Claude Code or what a batch does, **Then** the sentence stands there.
3. **Given** the command line guide, **When** the person reads about the song factory, **Then** the sentence stands there.

---

### User Story 2 - The sentence is true and the batches go on (Priority: P1)

A batch from the command line runs as before, whichever mode is stored in the studio.

**Why this priority**: batches are running that depend on it.

**Independent Test**: start a batch from the command line with a stand-in for Claude Code while **Offline**, then **Local only**, is stored.

**Acceptance Scenarios**:

1. **Given** **Offline** or **Local only** stored in the studio's settings, **When** an approved batch is started from the command line, **Then** its
   songs are sent to the stand-in as without a stored mode.
2. **Given** such a batch, **When** `factory stop` is run with its run folder, **Then** no further song starts.

### Edge Cases

- A batch that was started in the studio's window is stopped by both modes, and the guides keep saying so.
- `studio critique` with a local model from the command line follows a stored **Offline**; this is described already and doesn't change.
- After `factory stop` a song that has been sent already is finished.
- A test batch sends nothing to anyone; the sentence speaks of what a batch with Claude Code does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The sentence MUST stand in `docs/guides/ai-composer.md` with the description of the two modes, in `docs/guides/privacy-security.md`
  under "How to stop" and in `docs/cli/README.md` in the section about the song factory.
- **FR-002**: No guide may say that **Offline** or **Local only** stops everything on this computer; such a sentence MUST speak of the studio.
- **FR-003**: What the modes do, in the studio and on the command line, MUST NOT change.
- **FR-004**: The guides MUST still say that both modes stop a batch that was started in the studio.
- **FR-005**: No text inside the program changes; texts there that go too far are reported, not changed.
- **FR-006**: The tests MUST use a stand-in for Claude Code; no real program and no provider.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 guides hold the sentence in the named place.
- **SC-002**: With each of the 2 modes stored, 1 of 1 songs is sent to the stand-in, the same as without a stored mode.
- **SC-003**: 0 changed files of the program.
- **SC-004**: After `factory stop` 0 further songs start.

## Assumptions

- Whether the command line should follow the stored mode later is not decided here.
- Known text in the program that goes too far: the tooltip of **Offline** in the Models panel ("Nothing leaves this computer ..."). It is reported to
  the lead. So is "Offline: nothing leaves this computer." on the page about what is sent and to whom.
- Which public page names this behaviour: `docs/guides/ai-composer.md`, `docs/guides/privacy-security.md` and `docs/cli/README.md`. All three change.
