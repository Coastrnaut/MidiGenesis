# Feature Specification: Proof E window, the brief editor, Write, Apply and the offline route

**Feature Branch**: `feat/mg-3603-proof-e-window`
**Created**: 2026-12-15
**Status**: Draft
**Ledger**: MG-3603 (slice 2 of proof E; slice 1 is MG-3602, `specs/3602-mg-3602-proof-e-sentence-to-song-core`).
**Input**: lead split of 2026-12-15. MG-3602 delivered the Qt-free proof path over captured replies (brief, run,
write, check, repair, comparison). This slice adds the window around it: the brief editor, Brief and Write in the main
text box, a preview of each send, the person's Apply and Cancel, and the announced offline route. Live sends stay
parked: tests use captured replies only. The shared design (research, data model, contract) stays in the 3602 folder
and is read there, not copied.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Sentence to editable brief (Priority: P1)

The person types "a funk song at 104 BPM with a slap bass and a long horn break" and presses Brief. The studio shows
the brief: Band (lanes and roles), Feel (tempo, metre, groove, key), Form (sections and bars) and Sound (kit and
instruments). Each value is marked as said, inferred or unresolved. The person edits values and keeps the brief.

**Why this priority**: The brief is the new step; without it nothing else in proof E exists.

**Independent Test**: Offline, the local brief of a fixed sentence has the said values marked explicit, the rest
inferred from the funk profile, and nothing sent. With a captured interpreter reply, the same fields come from the
reply, checked against the profile, after a preview and consent.

**Acceptance Scenarios**:

1. **Given** no consented provider, **When** the person presses Brief, **Then** a local brief appears with tempo 104
   explicit, the funk profile named with its version, the rest inferred, the cost "0 calls", and nothing is sent.
2. **Given** a consented backend, **When** the person asks for an AI brief, **Then** the outbound text and the cost (1
   call) are shown first; only on confirm is one request sent; the reply's fields are shown with their marks.
3. **Given** an interpreter reply with a value the profile cannot play (a lane outside its range, an unknown kit),
   **Then** that value is shown as unresolved with the reason and Write is disabled until the person resolves it.
4. **Given** a brief, **When** the person edits Feel's tempo and keeps it, **Then** the kept brief has the edited value
   marked explicit, a new hash, and the old brief stays as it was.

---


### User Story 3 - The person approves, or the studio falls back offline, announced (Priority: P1)

The person reviews the preview and presses Apply, which commits the song to the main line; or Cancel, which adds nothing there. Without a
consented backend, Write uses the local engines and says so.

**Why this priority**: Person-only approval and an announced fallback are owner rules for every AI path.

**Independent Test**: Apply on the preview saves one project whose head is the kept chart with the brief recorded;
Cancel adds no main-line version; with no provider, Write produces an offline song labelled offline, from the same brief.

**Acceptance Scenarios**:

1. **Given** a preview, **When** the person presses Apply, **Then** the project's main line gets one version holding the
   kept chart text byte for byte with AI-written notes, the person's approval, the brief and its hashes.
2. **Given** a preview, **When** Cancel is pressed, **Then** the main line gets no version; the draft branch keeps
   the send records.
3. **Given** no consented provider, **When** Write is pressed, **Then** the studio announces the offline fallback,
   sends nothing, and previews a local-engine song whose tempo, metre, key, sections and lanes follow the brief.
4. **Given** a send fails for a consented backend, **Then** the studio never switches to another backend or to offline
   by itself; it shows the failure and offers the person the choices.


### Edge Cases

- The person declines a repair send's preview: the run ends `declined` with the last chart and its chart check errors
  shown; Apply stays disabled while chart check has errors.
- A chart whose build differs from the brief: shown beside Apply and recorded.
- The person edits the brief after a preview: the preview stays but Apply is refused `candidate.stale`; Write again.
- The main line moved after the preview: Apply is refused `candidate.stale`.
- Apply by anyone but the person: refused `candidate.person_only`.
- A send ended uncertain or cancelled (on any earlier run of the song): every new run is refused `proof_e.open_send` until
  the person closes it (`uncertain_closed`); it is never resent.
- The panel is closed while a send runs: the call is cancelled, the send stays open for the person to close, nothing
  reaches the main line and nothing is resent. Brief, Write, Apply and Discard are refused while a send runs.
- The text box changes after a preview: the send carries the sentence it was prepared with.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The main text box MUST offer Brief and Write on one sentence (1..4000 characters); no preset selection
  replaces the brief.
- **FR-002**: A brief MUST hold Brief v1 (steer d40c4f92a section 2): sentence, intent, profile id and version,
  explicit, inferred and unresolved values, tempo, metre map, key, tuning, sections, lanes (id, role, range,
  articulations), groove, checks, kit reference and locks; grouped for the person as Band, Feel, Form and Sound. Lanes
  and the kit come from the profile's dialect; others are unresolved. Locks name lanes the writer must leave empty.
  Every field is editable from the keyboard, and the explicit/inferred/unresolved mark is shown as text, not only colour.
- **FR-011**: The studio MUST never switch backend, provider or to offline by itself; any failure is shown and the
  person chooses.
- **FR-012**: The run MUST work on a draft branch (`brief/<run>`) of the open song's project: its send records are written there before and
  after each send (Round 3: saved before the request), the AI's chart and repairs stay there as candidates, and the
  project's main line gets no version until the person's Apply, which commits the kept chart with the brief, its hashes,
  the chart check results and the run record (as MG-3589 FR-017). Cancel adds nothing to the main line.
- **FR-014**: Before Apply, the studio MUST compare the built song with the brief (tempo, metre map, key, section names
  and bars, lanes with role and kit or instrument, locked lanes empty) and show and record every mismatch.
- **FR-015**: With no consented provider, Write MUST use the local engines from the brief, announce it, send nothing,
  and label the result offline.
- **FR-W01**: Each send (Brief with a backend, Write, each repair) MUST show its outbound text, size and cost before the
  person confirms it; nothing is sent without that confirm (MG-3602 FR-004, FR-007, FR-009).
- **FR-W02**: The offline Write MUST use the brief's profile preset (funk -> `funk`; industrial -> the `rock` stand-in,
  shown as a mismatch), tempo, key, metre and sections.
- **FR-W03**: A send without a known outcome on any `brief/*` branch of the song MUST block every new run
  (`proof_e.open_send`) until the person closes it; only the person closes it, recorded as `uncertain_closed`.
- **FR-W04**: Closing the window part that runs a send MUST cancel the call, never resend it and never write to the
  main line; while a send runs, Brief, Write, Apply and Discard MUST be refused.
- **FR-W05**: Apply's main-line version and its record (brief hash, chart hash, check counts, mismatches, run record
  hash) MUST be stored together or not at all, on the main version the result was shown on.

## Success Criteria *(mandatory)*

- **SC-W01**: test_proof_e_gui (offscreen, captured transport) passes: Brief, Write, repair confirm, Apply; Cancel;
  offline Write.
- **SC-W02**: core.proof_e_flow passes with the Apply, stale-Apply, Cancel and offline cases.
- **SC-W03**: Apply leaves main's head chart byte-identical to the kept chart, committed by the person.
- **SC-W04**: core.proof_e_flow refuses a new run while an earlier run's send is open and accepts it after the person
  closes it; test_proof_e_gui closes it with the button and closes the panel mid-send without a crash or a resend.

## Assumptions

- User Story 2 (brief to a checked, repaired chart) and its requirements are MG-3602's (specs/3602-mg-3602-proof-e-sentence-to-song-core); this slice keeps the story numbers. "Cancel" in the stories is the window's "Discard the result".

- Slice 1 (MG-3602) is on main (f3ff99c30, gate 8b).
- Captured replies only; no paid or CLI calls; a mock is never reported as a real model.
