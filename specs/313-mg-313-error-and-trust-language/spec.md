# Feature Specification: MG-313 Error and trust language

**Feature Branch**: `worktree-agent-ac0778c3a71955abc` (spec directory `313-mg-313-error-and-trust-language`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-313 Error and trust language: Define save/network/agent uncertainty labels and actionable recovery messages that state what is safe, what is unsaved and what to do. Acceptance: no false saved, completed, listened or cost claims in examples; a checker refuses examples that claim saved/completed/listened/cost without the state that justifies it."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: Where do labels and messages live? → A: `docs/round3/ux/messages.json` (schema 1: `labels`, `messages`) is the source; `docs/round3/ux/trust-language.md` holds the rules and a generated rendering of every message between `<!-- messages:begin -->` and `<!-- messages:end -->` (freshness-checked), so the MG-310 label scan also covers the copy.
- Q: How is a message's state declared? → A: `state` object with keys `save` ∈ {committed, pending, failed, none}, `task` ∈ {none, queued, running, validated, failed, interrupted, uncertain, cancelled}, `usage` ∈ {none, reported, unknown}, `network` ∈ {offline, local, remote}.
- Q: Which words count as claims? → A: saved claim = "saved", "is safe on disk", "all changes saved" (not "not saved", "unsaved", "save failed", "saving"); completion claim = "completed", "finished", "done", "succeeded"; listening claim = "listened", "heard", "sounds good", "sounds great", "listening test"; money claim = currency symbol or ISO code followed by a number; free claim = "free", "no cost", "costs nothing". Negated forms preceded by "not", "no" or "never" within three words are not claims.
- Q: Which fields are checked? → A: title, happened, safe, notSaved, and action labels; matching is case-insensitive and whole-word.
- Q: What is the message severity vocabulary? → A: banner (non-blocking, header area), dialog (blocking: consent, unsaved close, destructive confirm), inline (next to the control); task/background failures use banner or the task list, not dialogs (S397).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Messages that say what is safe and what to do (Priority: P1)

When saving fails, a provider cannot be reached, a request ends in an unknown state, a role's result fails musical
checks or a budget is reached, the musician sees a message that states what happened, what is safe, what is not
saved and what to do next, in plain glossary words, without blame.

**Why this priority**: Trust depends on never being told work is safe when it is not (AutoCreator section 4: error
banners specify what is safe, what remains unsaved and what to do).

**Independent Test**: the trust-language checker reads the message catalog; every message has the four parts
(what happened, safe, not saved, next step with at least one action), uses glossary labels and contains no blame
words.

**Acceptance Scenarios**:

1. **Given** the catalog, **When** the checker runs, **Then** every message has all four parts and at least one action.
2. **Given** a message without a "not saved" part, **When** the checker runs, **Then** it fails naming the message.

---

### User Story 2 - No false claims (Priority: P1)

Every example message is tied to an explicit state (for example save committed or not, response validated or not,
usage reported or not). Words that claim success ("Saved", "completed", "done"), listening ("listened", "sounds
good"), or money ("cost $0.42") are only allowed when the state justifies them.

**Independent Test**: the checker evaluates claim rules per example: "Saved" requires `save=committed`; "completed"
or "done" requires `task=validated`; any listening claim is always refused (the software does not listen); a money
amount requires `usage=reported` and must be labelled "estimate" unless `billing=confirmed` (never in this product);
"no cost" or "free" is refused for remote providers.

**Acceptance Scenarios**:

1. **Given** an example "Saved" with state `save=pending`, **When** the checker runs, **Then** it fails.
2. **Given** an example "The AI listened to your song", **When** the checker runs, **Then** it fails regardless of state.
3. **Given** an example "This cost $0.12" with `usage=unknown`, **When** the checker runs, **Then** it fails; with `usage=reported` it must say "estimated".

---

### User Story 3 - Uncertainty has its own words (Priority: P2)

Labels distinguish failed (definitely did not happen), interrupted (stopped, safe to resume), uncertain (may or may
not have reached the provider; may have cost money) and unknown cost. The studio never resends an uncertain
request automatically.

**Independent Test**: the label table defines each state with label, meaning, allowed actions and forbidden claims;
the checker verifies every task state from the MG-310 glossary has a label row.

### Edge Cases

- A save fails while a provider request is running: the message must say the provider result is kept in memory if it arrives, that paid requests are paused, and that nothing is saved until the disk problem is solved.
- Offline mode: messages must not mention a provider as if contacted.
- Local endpoint: the message must not claim data stayed on the computer (a local server may forward it).
- Retention: messages must not promise that a provider deleted data.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A label table MUST define state labels for save (Saved, Saving, Not saved, Save failed), network (Offline, Connecting, Provider unavailable, Consent needed, Budget reached), task (queued, running, waiting for review, approved, failed, interrupted, uncertain) and cost (Estimated cost, Cost unknown).
- **FR-002**: A message catalog MUST cover at least: save failed (disk full, permission, locked by another instance), recovery after crash, provider unreachable, timeout, authentication failed, consent declined, budget reached, uncertain dispatch, invalid response, candidate failed checks, stale proposal (song changed), lock conflict, cancel requested, offline mode, local endpoint warning, export failed.
- **FR-003**: Every message MUST state: what happened, what is safe, what is not saved (or "Nothing is unsaved"), and next actions (1 to 3 buttons with verb labels).
- **FR-004**: Every message MUST declare the state it is shown in (save, task, usage, network) so claims can be checked.
- **FR-005**: The checker MUST refuse: success/saved claims without the justifying state, completion claims without validated task state, any listening/hearing claim, money amounts without reported usage or without "estimate", "free/no cost" for remote providers, "deleted by the provider" promises, "your data never leaves this computer" for local endpoints, blame words ("you failed", "invalid input by you", "your fault"), automatic resend promises.
- **FR-006**: Messages MUST use MG-310 glossary labels and avoid its avoided words; MG-310 label scan covers this document.
- **FR-007**: A negative self-test MUST cover every refusal rule and part requirement.
- **FR-009**: The catalog MUST include reopening a song with pending tasks: nothing is sent until the user chooses Resume.
- **FR-010**: The catalog MUST include a late result arriving after cancel: it is kept as a candidate only after checks and never applied automatically.
- **FR-011**: Message text MUST NOT contain API keys, e-mail addresses or user-profile paths; the checker refuses key-shaped text, e-mail addresses and drive-letter user paths.
- **FR-008**: Each rule MUST cite S396, S397, S398, S310, S327 or S380, or an approved Round 3 decision.

### Key Entities

- **State label**: domain, label, meaning, allowed actions, forbidden claims.
- **Message**: id, trigger, state, title, happened, safe, not saved, actions, severity (banner, dialog, inline).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 16 or more messages, 100% with all four parts and declared state.
- **SC-002**: 0 unjustified saved/completed/listened/cost claims in the catalog.
- **SC-003**: Negative self-test detects 100% of seeded defect classes.

## Assumptions

- Messages are design copy; GUI code adopts them in later features. Existing message boxes (unsaved changes, recovery prompt) are mapped in the catalog's "today" notes.
- Claim checking is lexical and rule-based; it can be evaded by unusual wording, so authors use the catalog fields rather than free text.
- No user testing of the wording was performed (owner decision: no participant study).
