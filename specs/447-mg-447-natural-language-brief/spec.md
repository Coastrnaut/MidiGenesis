# Feature Specification: MG-447 Natural-language brief

**Feature Branch**: `447-mg-447-natural-language-brief`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-447 Natural-language brief: Save editable prompt and structured genre, mood, tempo, meter, duration, instruments and constraints. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Draft saved before any dispatch; no request on typing. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: First feature of the AI composer workspace phase; conservative predecessor MG-446
(arrangement integration). The brief is user-authored musical intent. It belongs to the song workspace of the open song
(the checkpoint draft bundle of the current branch), never to a provider and never to a panel. It is a draft: it never
becomes part of an accepted version by itself. Existing behaviour that stays unchanged: the Simple compose page
(MG-394), the composition wizard, the lead composer brief (MG-203), the durable session brief blob (MG-359), the
periodic checkpoint (MG-343) and the consent/budget/audit pipeline (MG-482..496).

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: When is a typed brief written to disk? → A: Each edit only marks the brief draft dirty (in memory); the periodic checkpoint (default every 10 s, MG-343) and the close checkpoint store it; Plan song stores it at once (a stage checkpoint) before anything else happens. No write per keystroke.
- Q: Where does the brief live when the song has several branches? → A: In the checkpoint draft bundle of the branch being edited, key `composer.brief`; switching branch shows that branch's brief (MG-382 already carries drafts with the branch).
- Q: What does Plan song hand over? → A: A dispatch ticket: the canonical brief text, its SHA-256 content hash, the branch and the checkpoint id that stored exactly that text. A ticket is only produced after the store reports success and the re-read stored draft equals the brief; the host's dispatcher receives only tickets.
- Q: What happens when the prompt asks to imitate an artist or a work? → A: The text is saved as typed (it is the musician's draft) and the editor shows a warning; Plan song is refused (`composer.brief.artist_reference`) before any save-and-dispatch, using the existing no-imitation detector (MG-249).
- Q: What prevents duplicate dispatches from repeated clicks? → A: Each Plan song press produces at most one ticket; while the host reports a dispatch in progress the action is disabled. Typing never produces a ticket.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Describe a song and keep the description (Priority: P1)

The musician types a free-text description of the song they want ("a slow, warm piano ballad that builds to a big last
chorus") and optionally fills structured fields: genre, mood, tempo, meter, duration, instruments and constraints
("keep the bass under C3", "no drums in the intro"). Whatever they type is kept with the song: closing and reopening the
song shows exactly the same brief.

**Why this priority**: Every later composer feature (plan card, plan editing, region instructions) starts from the
brief; losing it destroys the musician's work.

**Independent Test**: Edit every field, let the periodic checkpoint run (or close the song), reopen the workspace and
compare the restored brief with what was typed, field by field.

**Acceptance Scenarios**:

1. **Given** an open song workspace, **When** the musician types in the brief, **Then** the brief is marked unsaved at
   once and is stored by the next periodic checkpoint (default 10 seconds) or on close, without any provider contact.
2. **Given** a stored brief, **When** the workspace is reopened, **Then** the editor shows the same prompt and fields.
3. **Given** a brief with only structured fields (empty prompt), **When** saved, **Then** it is accepted.

---

### User Story 2 - Nothing is sent while typing; the draft is saved before any request (Priority: P1)

Typing, pasting or changing a field never starts generation and never contacts a model. Only an explicit action
("Plan song") starts work. Before any work is handed to an algorithm or a provider, the exact brief is durably saved;
if saving fails, nothing is started and the musician is told what happened and what is still unsaved.

**Why this priority**: This is the acceptance gate (Round 3 rule: save prompts before requests).

**Independent Test**: Type 1,000 edits and count dispatches (must be 0); press Plan song and verify, at the moment the
dispatch is received, that the stored draft equals the brief being dispatched; make the save fail and verify zero
dispatches.

**Acceptance Scenarios**:

1. **Given** any sequence of edits, **When** no explicit start action happens, **Then** zero dispatches and zero
   outbound requests occur.
2. **Given** a valid brief, **When** the musician presses Plan song, **Then** the brief is saved as a checkpoint first
   and the dispatch carries the saved brief's content hash and checkpoint id.
3. **Given** a read-only workspace or a failing save, **When** Plan song is pressed, **Then** no dispatch happens and an
   error says the brief was not saved and nothing was started.
4. **Given** an invalid brief (e.g. tempo 999), **When** Plan song is pressed, **Then** the field error is shown and
   nothing is saved as a dispatch ticket or started.

---

### User Story 3 - Structured fields are validated and used (Priority: P2)

Structured fields have clear limits (tempo 20..300 BPM, meter numerator 1..32 with denominator 1/2/4/8/16/32, duration
2..1200 seconds, genre from the genre catalog or blank, up to 16 instruments and 32 constraints). The brief converts into
the existing lead-composer brief so the offline planner can use it; explicit fields override what the prompt says.

**Why this priority**: Structured fields make the brief predictable for both offline and provider planning.

**Independent Test**: Validation table of valid and invalid values; conversion oracle into the lead composer brief.

**Acceptance Scenarios**:

1. **Given** an out-of-range or malformed field, **When** validated, **Then** a specific error names the field.
2. **Given** a valid brief, **When** converted for the planner, **Then** every set field appears in the planner brief
   with the same value and unset fields stay unset.

### Edge Cases

- Prompt at the size limit (16 KiB) accepted; one byte more refused; invalid UTF-8 or control characters (other than
  tab and line breaks) refused.
- A prompt that refers to imitating an artist or a work is kept as typed (it is the musician's text) but flagged; Plan
  song refuses it (`composer.brief.artist_reference`) with the existing no-imitation message and dispatches nothing.
- A stored brief draft that is malformed or has an unknown schema is not guessed: the editor starts empty and says the
  stored draft could not be read (the stored bytes are left untouched).
- Without a workspace (legacy mode) the brief cannot be saved durably, so Plan song is refused with a message to open or
  create a song workspace first.
- Pressing Plan song twice quickly starts at most one dispatch per press; the action is disabled while a dispatch is in progress.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST hold a brief with: free-text prompt, genre, mood, tempo, meter, duration, instruments
  (list) and constraints (list); every field except the prompt is optional.
- **FR-002**: The brief MUST have a versioned, strict text form; unknown versions, unknown fields, wrong types and
  over-long texts or lists MUST be refused as malformed; out-of-range values (e.g. tempo 999) MAY be kept in a draft
  and MUST be reported as field-specific validation issues that block starting; round trip MUST be exact.
- **FR-002a**: An empty brief (empty prompt and no structured field) MAY be saved as a draft but MUST NOT be started
  (`composer.brief.empty`).
- **FR-003**: Editing the brief MUST NOT start any generation, task, provider request or network activity.
- **FR-004**: Edits MUST be kept in the song workspace's checkpoint drafts: marked dirty immediately, stored by the
  periodic checkpoint (MG-343) and on close; reopening MUST restore the brief.
- **FR-005**: The only path that hands a brief to work MUST first store the exact brief durably and MUST yield a
  dispatch ticket naming the stored content hash and checkpoint; without a successful store no ticket exists and no
  dispatch occurs.
- **FR-006**: Storage failures (read-only workspace, store error, no workspace) MUST be reported with what is unsaved and
  that nothing was started.
- **FR-007**: The brief MUST convert to the existing lead-composer brief (MG-203) field by field.
- **FR-008**: The brief MUST NOT contain or store credentials; key-shaped text is refused.
- **FR-009**: All brief controls MUST have accessible names and be reachable by keyboard; the start action has a
  keyboard shortcut-free path (Tab + Enter).

### Key Entities

- **Song brief**: prompt plus optional structured fields; versioned text form; content hash.
- **Brief draft**: the latest brief text stored in the workspace checkpoint draft bundle under one reserved key.
- **Dispatch ticket**: proof that a specific brief (by content hash) was durably stored at a specific checkpoint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1,000 scripted edits produce 0 dispatches and 0 outbound requests.
- **SC-002**: 100% of dispatches observed in tests find the identical brief already stored when they are received.
- **SC-003**: Every failing-save scenario (read-only, store error, no workspace, invalid brief) produces 0 dispatches.
- **SC-004**: A brief with every field set is restored identically after reopening a workspace file.

## Assumptions

- The brief is stored per branch in the checkpoint draft bundle (key `composer.brief`); a separate prompt history is
  MG-450.
- The "Plan song" dispatch target in this feature is a host callback; the plan card and offline planning arrive in
  MG-451, provider task graphs in later features.
- The brief panel is an undocked widget; docking it into the Studio 2.0 shell pages belongs to the shell features
  (MG-402..406) and is a minimal seam here.
- Instrument names are free text (bounded); mapping them to General MIDI programs is left to the planner.

## Non-goals

- No provider request, plan generation or task graph is created by this feature.
- No change to the Simple compose page or the classic composition wizard.
- No raw transcript; the brief is not a transcript.
