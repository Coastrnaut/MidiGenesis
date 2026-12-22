# Feature Specification: MG-2206 One-bar diff request with base revision and stale refusal

**Feature Branch**: `feat/r7-g026-workspace`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2206 RS-003 residual: base revision and stale refusal exist (MG-194, MG-360, MG-366 pass) but there is no one-bar diff. After the musician edits one bar, the next AI request built for that edit carries only a one-bar diff (the changed bar and its available immediate neighbour bars, clamped at the song edges) plus the base revision id; a request whose base revision is no longer the branch head is refused as stale before anything is sent."

## Context

MG-194 (transactional edit tools), MG-360 (task assignment with a base revision) and MG-366 (manual edit synchronisation)
already record the base revision of a change and refuse a stale one when it is committed. MG-488 shares only the
selected music with a model. What is missing is the request that follows a one-bar edit: today an AI request built
after the musician changes one bar carries the whole song (or a region chosen by hand), so the model sees far more than
the edit, and the request itself does not say which version it was prepared against. Local region application
(MG-1061) only proves that the reply lands inside the region, not what was sent.

## Clarifications

### Session 2026-12-21

- Q: Does a change to a chord or a section label alone count as a one-bar edit? → A: No; only notes and controller events count (FR-001); a chord- or section-only change gives `ai.bar_diff.no_change`, and the window's chords and sections are shared as context.
- Q: When two or more bars changed, is the window widened or the request refused? → A: Refused with `ai.bar_diff.not_one_bar` naming the changed bars; nothing is silently widened (the MG-488 region request stays the route for wider edits).
- Q: Where is the stale check made, at build time or just before the send? → A: Both: the build refuses when the given head differs from the base, and a separate send check (`sendBarDiff`-style gate) re-checks against the head at send time and sends nothing when it differs (FR-005).
- Q: How is the "before" side of the changed bar shared? → A: As note rows in the same form as the after side, under a separate `before` key of the diff; neighbours appear once (after side only), since they are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next request after a one-bar edit carries only that bar and its neighbours (Priority: P1)

The musician edits bar 6 of a 12-bar song and asks the AI to continue from that edit. The request that is built (and
that a mock provider receives) contains the changed bar before and after the edit, bar 5 and bar 7 as read-only
neighbours, the base revision id, and nothing of bars 1-4 or 8-12 in any field.

**Why this priority**: it is the acceptance of the ledger row (AC-1): the payload for a middle bar must be small and
provably so.

**Independent Test**: build the request for the bar-6 edit of a fixture whose every bar carries a distinct marker; read
every field of the request the mock provider received; only the markers of bars 5, 6 and 7 appear.

**Acceptance Scenarios**:

1. **Given** a 12-bar song whose every bar has a distinct marker and an edit to bar 6 only, **When** the request is
   built and sent to a recording mock provider, **Then** the markers of bars 5, 6 (before and after) and 7 are present
   and no marker of any other bar appears in the system prompt, any turn text, any tool call, tool result, content
   block, tool definition, output schema or grammar.
2. **Given** the same request, **When** its text is read, **Then** it names the base revision id it was prepared
   against and the window bars 5-7 with bar 6 as the changed bar.
3. **Given** a planted request that presents the expected diff but also carries the full score in an auxiliary field
   (a tool result or content block), **When** the oracle inspects it, **Then** the oracle reports the foreign bars, so
   the test would fail on such a request.

---

### User Story 2 - Edges are clamped (Priority: P1)

The musician edits the first bar (or the last bar). The window has only the one neighbour that exists; nothing is
invented for a bar before the song start or after its end.

**Why this priority**: the ledger asks for the clamped edges explicitly ("a separate first-bar case").

**Independent Test**: edit bar 1 of the fixture; the request carries bars 1 and 2 only and says the window starts at
the song start. Edit bar 12; the request carries bars 11 and 12 only.

**Acceptance Scenarios**:

1. **Given** an edit to bar 1, **When** the request is built, **Then** the window is bars 1-2, the text says there is no
   bar before, and no marker of bars 3-12 appears in any field.
2. **Given** an edit to the last bar, **When** the request is built, **Then** the window is the last two bars and the
   text says there is no bar after.

---

### User Story 3 - A stale base is refused before anything is sent (Priority: P2)

Between building the request and sending it, the branch moved on (another edit was committed). The request still names
the old base revision, so it is refused with a stale code and the mock provider receives nothing.

**Why this priority**: the duplicate MG-3109 states it ("a stale base is refused"); the commit-time refusal exists, but
the send must not happen either.

**Independent Test**: build the request against revision A, then check it against head B; the check refuses with
`ai.bar_diff.stale` naming both ids and the mock provider records zero calls.

**Acceptance Scenarios**:

1. **Given** a request built against base revision A, **When** the branch head is B and the send is checked, **Then**
   the check refuses with `ai.bar_diff.stale` and nothing is sent.
2. **Given** the head is still A, **When** the send is checked, **Then** it passes and the mock provider receives
   exactly the built request.

### Edge Cases

- No bar changed between the base and the edited song: refused (`ai.bar_diff.no_change`), nothing built.
- Two or more bars changed: refused (`ai.bar_diff.not_one_bar`, naming the changed bars); the musician uses the existing
  region request (MG-488) for wider edits. Nothing is silently widened.
- Empty base revision id: refused (`ai.bar_diff.no_base`).
- A note that starts in the changed bar and lasts past its end belongs to the changed bar (onset rule, as in MG-488).
- A private track (MG-488) is never shared, also not when its notes are the ones that changed; only counts remain. If
  only private notes changed, the request is refused (`ai.bar_diff.private_only`).
- Tempo, meter and key of the window are shared (as in MG-488); notes of other bars are not.
- A song of one bar: window is that bar alone, both sides reported as unavailable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST find the bars whose shared musical content (notes by onset bar, per track) differs between
  the base song and the edited song, and build a request only when exactly one bar changed.
- **FR-002**: The request MUST carry the changed bar before and after the edit, and the immediate neighbour bars (one
  before, one after) as read-only context, clamped at the song start and end; it MUST carry no note of any other bar in
  any field.
- **FR-003**: The request MUST name the base revision id it was prepared against and the window (first bar, changed
  bar, last bar, 1-based), and say when a neighbour side is unavailable.
- **FR-004**: The request MUST follow the MG-488 sharing rules: private tracks never shared, metadata never read, title
  and track names only under the sharing toggles.
- **FR-005**: A check before sending MUST refuse a request whose base revision differs from the current branch head
  (`ai.bar_diff.stale`), and nothing MUST be sent then.
- **FR-006**: The refusal codes MUST be `ai.bar_diff.no_change`, `ai.bar_diff.not_one_bar`, `ai.bar_diff.no_base`,
  `ai.bar_diff.private_only` and `ai.bar_diff.stale`, each with a plain message.
- **FR-007**: The request MUST be deterministic: the same inputs give the same request bytes.
- **FR-008**: The feature MUST run in the composition core with no network, no provider call and no file access; the
  test uses a recording mock provider only.

### Key Entities

- **Bar diff request**: the request built after a one-bar edit: base revision id, window (first, changed, last bar),
  the changed bar before and after, the neighbour bars, and the prepared provider request.
- **Window**: the changed bar plus the neighbours that exist.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For an interior one-bar edit of the 12-bar fixture, 3 of 12 bars' markers appear in the sent request and 0
  of the other 9 appear in any field.
- **SC-002**: For a first-bar edit, 2 bars' markers appear and 0 of the other 10; for a last-bar edit the same holds
  mirrored.
- **SC-003**: The planted full-score request is reported by the oracle in 100% of the runs (the test fails on it).
- **SC-004**: A stale request is refused every time, with 0 calls reaching the mock provider.
- **SC-005**: Building the same request twice gives byte-identical text.

## Assumptions

- "Bar" uses the song's own time map (1-based bars in the request text, as in the studio).
- The changed-bar comparison covers notes (onset, duration, pitch, velocity, articulation, locked) and per-track
  controller events by tick; chords and sections are context only and are shared for the window as in MG-488.
- The neighbour bars are the edited song's bars (they did not change by FR-001).
- The commit-time stale refusal of MG-194/MG-366 is unchanged; this adds the send-time check.
- The existing MG-488 scoped context and the MG-3589 verb requests are unchanged (goldens stay byte-identical).
- Duplicate MG-3109 stays open in the ledger; its acceptance is covered by the same test.
