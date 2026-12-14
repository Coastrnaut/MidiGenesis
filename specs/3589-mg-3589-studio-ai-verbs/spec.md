# Feature Specification: Studio AI verbs (Create, Ask, Section edit, Global change)

**Feature Branch**: `feat/proof-d-specs` (implementation: `feat/mg-3588-3592-proof-d`)

**Created**: 2026-12-14

**Status**: Draft

**Input**: Proof D, part 2. Codex steer 03fe6f938 (Studio section): "With consent, send one turn containing the verbatim
sentence, base revision, complete current notes and maps, selection, locks and critique. Refuse context overflow ...
Create previews a new project. Ask answers with bar references and has no write capability. Section edit binds
occurrence, lanes and half-open tick interval. Global change names permitted fields and affected ranges. Display
before/after bars, changed notes, conflicts and unmet clauses. Require Apply. Reject stale bases, lock violations,
no-ops and edits outside scope ... Commit approval and version atomically. Cancel writes nothing. Undo restores the base
score hash." Codex d40c4f92a section 1: AI-written notes stay authoritative; engines work on copies; the writer gets
full notes, scope and locks and returns MG Chart fragments, surrounding bars, removals and the exact diff; only the
person approves a change to the active take. PM accept f5e409a19.

## What the code does today

- Create (`src/gui/simple_compose_page.cpp:226-239`, `src/shell/simple.cpp:24-52`) compiles local settings from the
  sentence, uses its first 60 bytes as the title and calls the offline composer; the AI never writes notes.
- MG-3570..3573 read and rebuild MG Chart text, open it as a workspace version with AI-written provenance and refuse
  engine writes over AI-written notes (`checkAiChartNotes`).
- MG-3575..3579 add scoped proposals, candidate records (reserve/confirm/release) and refusal tests; nothing in the
  studio sends a sentence to an AI and applies its reply.

## Clarifications

### Session 2026-12-14

Answered with the recommended option (autonomous run; reversible lead defaults).

- Q: In what form does the AI return a section edit and a global change? → A: Section edit: MG Chart text for the edited placement only (a pattern body for that occurrence), plus one unchanged bar before and after as context and an explicit list of removed events; context bars that differ from the base are refused (`ai.verb.context_mismatch`). Global change: the complete revised chart. Both are read by the MG-3570 reader; anything else is a reader diagnostic.
- Q: What is sent as "the complete current notes" for a song that has no chart source? → A: For a chart-backed song (imported by MG-3573 or made by Create) the current chart text plus the maps. Section edit and Global change need a chart-backed song and refuse others with `ai.verb.no_chart_source`; Ask on such a song sends the notes as MGL text.
- Codex ruling 9ede3ea1b (relayed by the lead, 2026-12-14), item 4: chart-only edits are fine for D. After a manual note edit, the studio compares the chart's expanded events with the song's current events before sending; when they differ (the chart is stale) the edit verbs refuse explicitly with `ai.verb.chart_stale` naming the differing lanes and bars (reconciling manual edits back into the chart is not part of D). Ask stays read-only and always sees the complete current notes: chart text when it matches the song, otherwise the song's notes as MGL text with a line saying the chart is out of date.
- Q: How does Create's result become a project? → A: The preview holds a root candidate in a new, unsaved project; Apply saves the project with that candidate as its first version (AI-written provenance); Cancel discards the unsaved project.
- Q: When the person edits the song while a preview is open, what happens? → A: The preview stays visible but Apply refuses `candidate.stale`; the person can resend (a new, counted call) or discard.
- Q: How many questions may the studio ask before sending? → A: At most one per send (the first unresolved ambiguity or conflict); after it is answered the request is rebuilt and, if another ambiguity remains, the next question is asked before the preview. No question is ever sent to the AI.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Create a song from a sentence (Priority: P1)

The person types a sentence ("an industrial metal song at 140 BPM with a half-time bridge") and chooses Create. The
studio shows the AI, the verb and the scope beside the sentence, sends one turn after the preview of US1 in MG-3588,
and shows the returned song as a preview of a new project. Apply creates the project; Cancel writes nothing.

**Why this priority**: It is the first sentence-to-song path the owner asked to prove end to end.

**Independent Test**: Feed a captured reply (a valid MG Chart song) through the fake claude; check the preview, then
Apply and Cancel separately.

**Acceptance Scenarios**:

1. **Given** a sentence and Claude Code consented, **When** Create is chosen, **Then** the outbound text holds the
   sentence verbatim, the verb `create` and the chart format guide, and the preview shows them before Send.
2. **Given** a valid returned chart, **When** the preview opens, **Then** it shows the song's sections, lanes, tempo,
   length and the AI provider, and no project exists yet.
3. **Given** the preview, **When** Apply is pressed, **Then** one new project is created whose head version holds the
   returned chart text byte for byte with AI-written provenance; **When** Cancel is pressed, **Then** nothing is written.
4. **Given** a reply that is not a valid chart, **When** it arrives, **Then** the preview shows the reader's diagnostics
   with line numbers, Apply is disabled and nothing is resent.

---

### User Story 2 - Ask about the song (Priority: P1)

The person asks a question ("why does the chorus feel weaker than the verse?"). The reply is shown with bar references
the person can click. Ask can never change the song.

**Why this priority**: The read-only verb proves the context sent is complete without any write risk.

**Independent Test**: Captured reply with bar references; check the song hash before and after and that no Apply exists.

**Acceptance Scenarios**:

1. **Given** an open song, **When** Ask is sent, **Then** the outbound text holds the sentence verbatim, the base revision
   id, the complete notes and maps (tempo, metre, sections, lanes), the selection, the locks and the latest critique.
2. **Given** a reply with bar references, **When** it is shown, **Then** each reference that names an existing bar
   selects that bar when clicked, and references to bars that do not exist are shown as plain text with a marker.
3. **Given** a reply that contains chart fragments, **When** Ask shows it, **Then** no Apply control exists and the song
   hash is unchanged.

---

### User Story 3 - Edit one section occurrence (Priority: P1)

The person selects bars 17-24 of the bass and drums in the second chorus and asks "make the drums half-time here". The
request binds the occurrence, the lanes and the half-open tick interval. The reply comes back as a scoped replacement;
the studio shows before/after bars, changed notes, conflicts and unmet clauses. Apply commits it as one version.

**Why this priority**: Occurrence-local editing of AI-written songs is the core of proof D and C.

**Independent Test**: Captured replies for: in-scope change, out-of-scope change, lock violation, no-op, stale base,
cancellation; check the version history and the refusal codes.

**Acceptance Scenarios**:

1. **Given** a selection, **When** Section edit is sent, **Then** the outbound scope names the section occurrence id, the
   lane ids and the interval [start tick, end tick) and the locks inside it.
2. **Given** a reply that changes only notes inside the scope, **When** it is previewed, **Then** before/after bars,
   added and removed notes, sounding notes and pedal/bend state at both boundaries, conflicts and unmet clauses are shown,
   and Apply is enabled.
3. **Given** a reply that changes a note, controller or bend outside the scope, **When** it arrives, **Then** it is
   refused (`regen.outside_scope`) and the song is unchanged.
4. **Given** a reply that changes a locked note or lane, **Then** `regen.lock_violation`; a reply equal to the base,
   **Then** `ai.verb.no_op`; the song moved since the request, **Then** `candidate.stale` at Apply.
5. **Given** a shared pattern used in other occurrences, **When** a section edit is applied, **Then** only the edited
   occurrence changes (the pattern is copied for that placement) and every sibling occurrence is byte-identical.
6. **Given** an applied edit, **When** Undo is used, **Then** the score hash equals the base score hash.

---

### User Story 4 - Make a global change (Priority: P2)

The person asks "raise the whole song by a whole step" or "make every chorus louder". The request names the permitted
fields (pitch, velocity, length, timing, program, controllers) and the reply's affected ranges are shown before Apply.

**Why this priority**: Needed for proof D's four verbs; lower risk of local damage only because the fields are named.

**Independent Test**: Captured replies that change only permitted fields, and one that changes another field.

**Acceptance Scenarios**:

1. **Given** a global request, **When** it is prepared, **Then** the permitted fields are chosen by the person (default:
   the fields the sentence names, shown for confirmation) and sent with the request.
2. **Given** a reply that changes a field outside the permitted set, **Then** `ai.verb.field_not_permitted`, nothing
   applied.
3. **Given** a valid reply, **Then** the preview lists every affected range (section occurrence, lanes, bars) and the
   count of changed notes per lane; Apply commits once; Undo restores the base hash.

---

### User Story 5 - Ambiguity, refusal, cancellation (Priority: P1)

When the target is ambiguous ("the chorus" and there are three) or controls conflict (sentence says 90 BPM, tempo
field says 140), the studio asks the person one question before sending. When the AI refuses, the refusal is shown.
Cancel at any point writes nothing.

**Why this priority**: Proof D's 24 captured cases must include refusal, ambiguity, cancellation and stale state.

**Independent Test**: Captured cases for each.

**Acceptance Scenarios**:

1. **Given** an ambiguous target, **When** a verb is chosen, **Then** the studio asks which occurrence (listing them) and
   sends nothing until answered.
2. **Given** conflicting controls, **Then** the studio names the conflict and asks which value wins; nothing is sent.
3. **Given** a reply that declines the task, **Then** the decline text is shown, nothing is applied and nothing resent.
4. **Given** a send in progress, **When** Cancel is pressed, **Then** the run is stopped, nothing is written to the song,
   nothing is resent, and the attempt is recorded as cancelled.

### Edge Cases

- Context overflow: the full notes and maps do not fit the route's limit: refused before the preview
  (`ai.verb.context_overflow`); never truncated silently.
- The reply names an occurrence or lane id that does not exist: `ai.verb.unknown_target`.
- A section edit whose returned fragment ends on a note still sounding at the end tick: shown as a boundary conflict;
  Apply only after the person accepts the conflict.
- A base note that starts before the begin tick and sounds into the scope is kept unchanged (as MG-3579's crossing-notes
  case); a reply that shortens or removes it is `regen.outside_scope`.
- The AI asks for a tool or more information: shown as text; a second send needs its own preview and Send (Codex
  d40c4f92a: "An AI-requested tool needs a second explicit send").
- A manual note edit after the chart was imported: Section edit and Global change refuse `ai.verb.chart_stale` before the
  preview (lanes and bars named); Ask sends the current notes as MGL text instead of the stale chart.
- Ask on a song that changed after the question was sent: the answer is shown with a note that the song has changed
  since (base revision named); nothing is written.
- No AI connected: the message of MG-3588 US1 scenario 4; local generation is offered only as the person's own choice.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer four verbs, Create, Ask, Section edit and Global change, each showing the selected
  provider, the verb and the scope beside the person's original sentence.
- **FR-002**: Each verb MUST send exactly one user turn through the MG-3588 route holding: the sentence verbatim, the
  verb, the base revision id, the complete current notes and maps, the selection, the locks and the latest critique
  (Create: the sentence, the verb and the format guide only).
- **FR-003**: The outbound text MUST be built deterministically: the same song, selection, sentence and verb give the
  same bytes (so captured cases can check the exact transmitted text).
- **FR-004**: A request that does not fit the route's limit (MG-3588 FR-017: 400,000 bytes of user text, or a lower
  configured limit) MUST be refused before the preview
  (`ai.verb.context_overflow`); nothing is truncated.
- **FR-005**: Before sending, the studio MUST ask one question at a time when the target is ambiguous or controls
  conflict (the first unresolved one; after an answer the request is rebuilt and checked again), MUST send nothing until
  every question is answered, and MUST never send the question to the AI. A target is ambiguous when the sentence names
  a section label with more than one occurrence and no occurrence is selected; controls conflict when the sentence states
  a tempo, key or metre that differs from an explicit field value.
- **FR-006**: Ask MUST have no write capability: no Apply, no candidate, no version.
- **FR-007**: Section edit MUST bind the section occurrence, the lane ids and a half-open tick interval; Global change
  MUST bind the permitted fields and report the affected ranges.
- **FR-008**: Create, Section edit and Global change replies MUST be read as MG Chart text (a song for Create, fragments
  with surrounding bars and removals for the edits) and turned into a candidate in the MG-3590 candidate store with the
  parent version, verb, provider, CLI version, call record id and the request hash.
- **FR-009**: The preview MUST show before/after bars, added and removed notes, boundary state (sounding notes, pedal,
  bends) at the scope edges, conflicts and unmet clauses of the sentence that the studio can check (target, lanes,
  fields); clauses it cannot check are listed as "not checked".
- **FR-010**: The studio MUST refuse, with the song unchanged: changes outside the scope (`regen.outside_scope`), lock
  violations (`regen.lock_violation`), no-ops (`ai.verb.no_op`), stale bases (`candidate.stale`), unpermitted fields
  (`ai.verb.field_not_permitted`) and unknown targets (`ai.verb.unknown_target`).
- **FR-011**: Apply MUST commit the person's approval and the new version atomically (reserve, commit, confirm; release
  when the commit fails); Cancel MUST write nothing; Undo MUST restore the base score hash.
- **FR-012**: A section edit of a shared pattern MUST copy the pattern for the edited placement only; every other
  occurrence stays byte-identical in the chart text and the score.
- **FR-013**: The engines MUST never write over AI-written notes in these flows: every change reaches the song only as a
  candidate the person applied.
- **FR-015**: Section edit replies MUST hold the edited placement, one unchanged bar of context on each side and the
  removed events; differing context bars are refused (`ai.verb.context_mismatch`). Global change replies MUST be the
  complete revised chart.
- **FR-016**: Section edit and Global change MUST refuse songs without a chart source (`ai.verb.no_chart_source`); Ask
  sends such songs as MGL text.
- **FR-018**: Before building a Section edit or Global change request, the verb layer MUST expand the song's chart and
  compare the expanded events with the song's current events; any difference MUST refuse `ai.verb.chart_stale` naming the
  differing lanes and bars, with nothing sent. Ask MUST send the chart only when it matches; otherwise it MUST send the
  complete current notes as MGL text, marked as such, and stays read-only (Codex ruling 9ede3ea1b item 4).
- **FR-017**: Create's Apply MUST save a new project whose first version is the root candidate; Cancel discards the
  unsaved project.
- **FR-014**: Each verb's result (applied, cancelled, refused with code, declined) MUST be recorded with the call record
  id of MG-3588.

### Key Entities

- **Verb request**: verb, sentence, base revision, scope (occurrence, lanes, interval or permitted fields), locks,
  critique, outbound text and its hash.
- **Verb reply**: raw reply hash, parsed chart (song or fragments), diagnostics, decline text.
- **Verb preview**: candidate id, before/after view, changed notes, boundary state, conflicts, unmet clauses.
- **Verb outcome**: applied (new version id), cancelled, refused (code), declined; call record id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every captured case, the transmitted text equals the expected bytes (0 differences).
- **SC-002**: 0 changes to the song from Ask, Cancel, refused replies or declined replies.
- **SC-003**: For every applied edit, Undo restores the base score hash (100%).
- **SC-004**: For every applied section edit, 0 changed notes, controllers or bends outside the bound scope, and 0 changed
  sibling occurrences.
- **SC-005**: A person reaches the preview of a section edit in at most 3 actions after selecting the bars
  (verb, sentence, Send).

## Assumptions

- The editable brief (Band, Feel, Form, Sound) of Codex d40c4f92a section 2 belongs to proof E and is out of scope;
  Create here sends the sentence as typed.
- Critique is the latest stored critique of the song, or "none" when there is none; this feature does not run critique.
- Dialect: a Create reply is read with the dialect the sentence's genre names (industrial or funk) when it does, else
  with the dialect the person picks in the preview (default industrial).
