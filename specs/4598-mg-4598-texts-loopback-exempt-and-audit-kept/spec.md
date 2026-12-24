# Feature Specification: The texts say loopback sends are exempt and audits are kept

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4598 (T1 privacy text; decision 446, dialogue B; research R155 result-b rows 190, 233, 338 and result-a row 116). The texts
say every send asks first, but a model server on this computer is exempt by default (MG-171); and the pages say no audit row is kept,
but the studio keeps one per exchange (MG-4207). The MG-171 exemption stays; only the texts change.

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- Consent default: `ConsentPolicy::loopback = LoopbackConsent::Exempt` (include/midigenesis/ai/consent_policy.h:16-23); a loopback endpoint
  asks only under `Require`, set by the Models panel check box "Ask before contacting model servers on this computer"
  (src/gui/panels.cpp:732).
- The project header's provider tooltip ends with "Nothing is sent without your consent." (src/shell/project_header.cpp:286). With a
  local server listed this is wrong by default. **Shown text: needs the owner's yes.**
- docs/guides/engines.md:193 and :586 say "each destination and model asks for consent first". Wrong for a loopback server by default.
- docs/guides/ai-composer.md:733-737 already says a local server needs no consent by default (no change).
- The project audit table of MG-490, `provider_audit` (src/workspace/schema/0003_provider_audit.sql), is filled by the studio's
  `persistent_audit` layer for every exchange of a song open for writing (src/gui/mainwindow.cpp:296-320; src/qt/provider_factory.cpp:464-477).
  The command lines do not add that layer (only src/gui builds it).
- Yet the pages say the table is not filled: docs/guides/ai-composer.md:1329 ("Not switched on yet ... the studio and the command lines
  do not fill it"), docs/guides/privacy-security.md:408 and :671. ai-composer.md:1322 ("the studio does not save these audits yet") is
  about the separate `.mgaudit` session files and stays.
- The older `audit` table (0001_initial.sql:208) is written by no product code; the pages do not describe it, so no change for it.

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: What does the header tooltip say? → A: Proposed, WAITING FOR OWNER: "A provider on another computer asks for your consent before
  the first send. A model server on this computer is used without asking, unless you switch on *Ask before contacting model servers on
  this computer*." (Reader T1R, 2026-12-24: the first proposal began "Cloud providers ask ...", which left out a model server on another
  computer of the local network, which always asks; the wording now matches the engines.md sentence. Still waiting for the owner.)
  Until the owner says yes the header string stays as it is, and only the pages change. The yes is recorded in an "Owner decisions"
  section at the end of this spec.md (date, time in EST, the owner's words verbatim, the relaying session) and named in the ledger
  notes.
- Q: Does the header text follow the setting? → A: No; the sentence names both cases, so it is right under either setting. A test ties it
  to the consent default so a change of the default is noticed.
- Q: What do the engines.md lines say? → A: "Accepting a URL does not contact it. A destination on another computer asks for your consent
  first; a model server on this computer does not, unless you switch on *Ask before contacting model servers on this computer* in the
  Models panel." (guide text, no owner gate)
- Q: The ledger names ai-composer.md:735 as wrong; is it? → A: No, at the copy's commit it already says a local server needs no consent by
  default; it stays (FR-006), recorded so the converge does not look for a change there.
- Q: What do the audit lines say? → A: "The studio fills this table: one row for every AI exchange of a song that is open for writing.
  The command lines do not." It replaces the "Not switched on yet ..." sentence at each place. The sentence right after it, which lists
  what is kept of a request today (budget rows, and for Claude Code one line in `calls.jsonl`), gains "this audit row" at its start so it
  does not read as the whole list (reader T1R, 2026-12-24: without that, the next sentence at ai-composer.md:1329-1330,
  privacy-security.md:408-409 and :671-672 still said only budget rows are kept). The rest of each section is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The texts match what happens to a local model (Priority: P1)

A person uses LM Studio on this computer. The header and guides told them every send asks first; it does not by default. With this
feature the texts say so and name the setting that makes it ask.

**Why this priority**: a consent statement is wrong (T1).

**Independent Test**: read the header tooltip with a local provider listed, and the two engines.md lines.

**Acceptance Scenarios**:

1. **Given** the owner approved the sentence, **When** the header shows a local provider, **Then** the tooltip ends with the approved sentence.
2. **Given** docs/guides/engines.md, **When** read at :193 and :586, **Then** they say cloud destinations ask first and a server on this
   computer does not by default, naming the check box.
3. **Given** the consent default changed from Exempt, **When** the tests run, **Then** the header test fails.

### User Story 2 - The pages say the studio keeps an audit row (Priority: P1)

**Why this priority**: a record statement is wrong: the person is told nothing is kept when a row per exchange is (T1).

**Independent Test**: read the three audit lines and compare with the studio's chain.

**Acceptance Scenarios**:

1. **Given** ai-composer.md:1329 and privacy-security.md:408 and :671, **When** read, **Then** they say the studio fills the table for a song
   open for writing and the command lines do not.
2. **Given** ai-composer.md:1322, **When** read, **Then** it is unchanged (session files, not the table).

### Edge Cases

- Read-only song: the studio says it keeps no row (mainwindow.cpp:296); the page wording "open for writing" covers it.
- A local server reached over the network (not loopback): it always asks; the sentence says "on this computer".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The header tooltip MUST end with the owner-approved sentence (proposal in Clarifications; WAITING FOR OWNER). Until approved, it is unchanged.
- **FR-002**: docs/guides/engines.md:193 and :586 MUST say a model server on this computer is used without asking by default and name the
  check box that makes it ask.
- **FR-003**: docs/guides/ai-composer.md:1329 and docs/guides/privacy-security.md:408 and :671 MUST say the studio fills the project audit
  table for every exchange of a song open for writing, and the command lines do not.
- **FR-004**: The MG-171 exemption and its default MUST stay.
- **FR-005**: A test MUST pin the header sentence and fail if `ConsentPolicy{}.loopback` is not `Exempt`.
- **FR-006**: ai-composer.md:733-737 and :1322 MUST stay unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: 0 guide lines say a loopback send asks first by default (today 2 in engines.md); after the owner's yes, the header too (today 1).
- **SC-002**: 0 pages say the studio keeps no audit row (today 3).
- **SC-003**: The planted fault (header says every send asks first) turns the FR-005 test red and no other test. This plant waits for
  the owner's text, because the test pins the approved sentence (tasks T004, T008). Before the owner's answer, two plants run (tasks
  T012): the consent default set to Require turns the default check red, and an old page sentence put back turns the guide wording check
  red. Each CTest log is kept outside the repository (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4598-<plant>.log). (Reader T1R,
  2026-12-24, after research R171/R172.)

## Assumptions

- The page lines are plain Markdown outside Sphinx and MyST; nothing of MG-1171..1183 is touched (B10.5).
- MG-4597 changes the same header file (project_header.cpp:286 area); the implementer of the second merges onto the first.
- Text only: nothing sent to an AI, no consent rule, no send, resend or switch, and nothing stored changes (FR-004).
