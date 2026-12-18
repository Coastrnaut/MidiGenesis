# Feature Specification: Main text box creates a song through Create on every provider (MG-3660)

**Feature Branch**: `feat/mg-3660-factory-route` (song factory drop 1, with MG-3655)

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3660 Main text box creates a song through Create on every provider, with no silent
fallback. AC-1 with Claude Code or the Claude API chosen, the main text box sends the typed request to Create (exact
preview, consent, guards, records). AC-2 when the chosen AI backend is missing or not connected, Create refuses with a
named, announced reason and offers offline as an explicit choice; it never makes an offline song silently. AC-3 with no
song open (start screen), Create makes a new project from the reply. AC-4 offscreen GUI tests for each case with a fake
claude and a mock provider; nothing sent before consent." Design: eng-song-factory-proposal section 3.10 (owner
decisions 194/195).

## Background

The main text box (the simple compose page) has a Create button. MG-3589 sends its sentence to the AI verbs panel when
Claude Code is chosen and connected. Three gaps remain: with the Claude API chosen, Create makes an offline song; with
Claude Code chosen but missing, a refusal exists (0f8d46bec) but it names only Claude Code and offers no explicit offline
choice; and with no song open, the AI path refuses, so the start screen cannot make a new song with the AI.

Divergence (predecessor not built): MG-3659 (the per-song generation record) is not built. Until it lands, the chosen
route's own call record (MG-3588 for the CLI, MG-3655 for the API) is the record written before the song is shown.

## Clarifications

### Session 2026-12-17

Autonomous run: each question resolved with the recommended default (reversible lead decision under the standing
autonomy rules).

- Q: Where does the API's unavailable reason come from? → A: From the API route's build on the person's click (no key,
  no cost limit, unpriced model, network consent declined, key ring); the reason text is shown as is.
- Q: How long does the offline button stay? → A: Until the text changes or Create is pressed again; it never presses
  itself.
- Q: Is the new-song window modal? → A: No; a separate window owned by the main window, closed by Apply or Close.
- Q: How is the new song folder named? → A: With the quick start's rule from the first words of the description (a free
  name when it exists), in the quick start's default songs folder.
- Q: Where do the call records of a start-screen Create stay? → A: In the route's own data folder, as for any Create;
  they are not moved into the new song folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Create through the chosen AI from the main text box (Priority: P1)

A person who chose Claude Code or the Claude API types a description in the main text box and presses Create. The AI
verbs panel opens with Create and the typed text, prepared for its preview. Nothing is sent until the person confirms
there (and gives the song's consent the first time). The reply is applied as a new chart song.

**Why this priority**: It is the main way to make a song with the AI; today the API choice silently makes an offline
song.

**Independent Test**: With the API route chosen over the scripted mock, press Create: the panel holds the Create verb and
the exact typed sentence, the mock has 0 calls before Confirm and 1 after, and no offline job started.

**Acceptance Scenarios**:

1. **Given** the Claude API is chosen and available, **When** the person presses Create, **Then** the AI verbs panel
   shows Create with the typed text verbatim and its preview, nothing is sent, and no offline job starts.
2. **Given** Claude Code is chosen and connected, **When** the person presses Create, **Then** the same happens through
   the Claude Code route (the existing MG-3589 behaviour is unchanged).
3. **Given** the panel is prepared, **When** the person confirms (and allows the song's consent), **Then** exactly one
   request is sent and its call record is written before the reply is shown.

---

### User Story 2 - A chosen AI that is not available refuses by name, offline only on request (Priority: P1)

When the chosen AI cannot be used (Claude Code missing or not connected; the Claude API without a key, a cost limit or a
price; the person declined the network consent), Create refuses, names the AI and the reason, sends nothing and makes no
offline song. A separate button, "Make an offline song instead", appears with the refusal; only pressing it makes the
offline song, which is labelled offline.

**Why this priority**: CLAUDE.md forbids a silent fallback; the person must choose offline themselves.

**Independent Test**: With Claude Code chosen and missing, press Create: refusal `ai.backend.unavailable` naming Claude
Code, no offline job; press the offline button: one offline job starts and the note says it is an offline song.

**Acceptance Scenarios**:

1. **Given** Claude Code is chosen but not found, **When** the person presses Create, **Then** the refusal is
   `ai.backend.unavailable`, it names Claude Code and the reason, nothing is sent and no offline job starts.
2. **Given** the Claude API is chosen but no cost limit is set, **When** the person presses Create, **Then** the refusal
   is `ai.backend.unavailable` naming the Claude API and the missing cost limit; no other AI and no offline job is used.
3. **Given** a refusal is shown, **When** the person presses "Make an offline song instead", **Then** one offline job
   starts and the page says the song is made offline (no AI).
4. **Given** the person edits the text after a refusal, **When** they press Create again, **Then** the chosen AI is tried
   again; the offline button never runs by itself.

---

### User Story 3 - Create a new song from the start screen (Priority: P2)

With no song open, the person types a description and presses Create. A new-song window opens with the AI verbs panel
on a temporary, unsaved song. Nothing is written to disk before a valid reply is applied. When the person applies the
reply, a new song folder is made (in the usual songs folder, named from the description) and the chart song is stored
there and opened.

**Why this priority**: The start screen is where a new person begins; today it cannot use the AI.

**Independent Test**: With no song open and the API mock chosen, press Create: no song folder exists; confirm and apply:
one new song folder exists, the window shows the new song, and its score has the reply's sections.

**Acceptance Scenarios**:

1. **Given** no song is open, **When** the person presses Create with an AI chosen, **Then** the new-song window opens
   prepared with Create and the text, and no song folder is created.
2. **Given** the new-song window, **When** the reply is invalid or the person closes the window, **Then** no song folder
   is created.
3. **Given** a valid reply, **When** the person applies it, **Then** a new song folder is created, the chart song is
   stored there as the first version, and the main window opens it.

### Edge Cases

- No AI chosen: Create makes the offline song as today, and the page says it was made offline (FR-004).
- Both Claude Code and the Claude API configured: Claude Code is the chosen route for the verbs (MG-3655 order); when it
  is missing, the API is not used in its place.
- The person declines the song's consent in the panel: nothing is sent; the main text box keeps the text.
- The songs folder cannot be created (permissions, disk): the reply stays in the new-song window, nothing is lost, and
  the reason is shown.
- A folder with the proposed name exists: a free name is chosen (the same rule as the quick start).
- A second Create while the new-song window is open: the same window comes forward with the new text (FR-008).
- Empty text: Create refuses `ai.verb.sentence` as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With Claude Code or the Claude API chosen, Create on the main text box MUST open the AI verbs panel with the
  Create verb and the typed text verbatim, prepared for its preview, for either route.
- **FR-002**: The route's preview, consent, guards and per-call record MUST apply unchanged; nothing is sent before the
  person confirms in the panel.
- **FR-003**: With an AI chosen but not available, Create MUST refuse with `ai.backend.unavailable`, naming the chosen AI
  and the reason, and MUST NOT send anything, start an offline job or use another AI.
- **FR-004**: The refusal MUST show a separate, labelled "Make an offline song instead" button; only that button starts
  the offline song, and the page then says the song was made offline (no AI). With no AI chosen, Create makes the
  offline song as today and the page says so.
- **FR-005**: With no song open, Create MUST open a new-song window whose AI verbs panel works on a temporary, unsaved
  song; a song folder is created only when a valid reply is applied, and the main window then opens that song.
- **FR-006**: The route's call record MUST be written before the reply is shown (the MG-3659 record replaces it when it
  is built).
- **FR-008**: While a new-song window is open, Create on the main text box MUST bring that window forward with the new
  text prepared, not open a second window.
- **FR-009**: The new-song window MUST give every control an accessible name and work by keyboard (the AI verbs panel's
  own rules apply; Close is reachable with Escape).
- **FR-007**: Tests MUST use only a fake claude or the scripted mock provider and make no outbound connection.

### Key Entities

- **Chosen AI**: the verb route the person chose (`cli` or `api`), or none.
- **Unavailable reason**: the named AI and the reason it cannot be used now.
- **New-song window**: a temporary unsaved song with the AI verbs panel, saved to a new song folder on Apply.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With either AI chosen and available, Create opens the prepared panel with 0 requests sent before Confirm,
  in 100% of test runs.
- **SC-002**: With an AI chosen and not available, 0 requests and 0 offline jobs start on Create; exactly 1 offline job
  starts after the offline button.
- **SC-003**: From the start screen, 0 song folders exist before Apply and exactly 1 after a valid Apply.
- **SC-004**: Tests make 0 outbound connections.

## Assumptions

- The songs folder is the quick start's default (Documents/MidiGenesis), and folder names follow the quick start's rule.
- The new song's chart keeps the reply's dialect and writer, as an applied Create does in an open song.
- The reason text for the API comes from the MG-3655 route (no key, no cost limit, unpriced model, consent not given).
