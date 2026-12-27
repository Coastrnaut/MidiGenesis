# Feature Specification: MG-1451 Candidate chooser, musician: create (CAP-0133)

**Feature Branch**: `feat/spec-ahead-7` (spec folder `specs/1451-mg-1451-candidate-chooser-musician-create-cap-0133`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "AC-1: From the candidate chooser the musician can ask for a candidate that regenerates one scope: one track with an alternate engine, a selected region, or a selected phrase (a bounded set of at most N alternatives). In every case the notes outside the scope are byte-identical to the song, the candidate lists its metric changes, and rejecting it leaves the song unchanged. Test core.candidate.scoped_regeneration. AC-2: Restyling a song creates a candidate that keeps the melody notes and the section form and changes only feel, genre or texture tracks. Test core.candidate.restyle_keeps_melody."

**Dependency**: none unpassed. Sibling parts of CAP-0133 already passed: MG-1452 (MIDI re-import candidate), MG-1454 (approval inbox); MG-1453 (section reorder) is planned in this group. Uses the existing scoped regeneration (MG-113/MG-1059), draft-branch candidates and the existing metric report. Offline engines only: no provider is called.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: What is a "phrase" for the phrase scope? → A: One track and a contiguous bar range that the musician selects and that lies inside one section; the same unit the phrase lineage report (MG-3048) uses. A range crossing a section boundary is refused.
- Q: Where do the metric changes come from? → A: From the existing candidate comparison against the base version (the symbolic measures already reported, with unknown values kept unknown); no new metric and no aggregate score.
- Q: What owns the alternatives as candidates? → A: Each request is recorded as one chooser task of the song, and its alternatives are that task's stored candidates, each on its own draft branch, so the existing inbox, compare and reject flows apply unchanged.
- Q: How are seeds chosen? → A: Seed k of a request is the request seed plus k (k = 0..N-1); the request seed is recorded, so a request can be repeated exactly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for alternatives of one scope (Priority: P1)

The musician selects a scope in the candidate chooser — one track (to be regenerated with a different engine), a region (bars across chosen tracks), or a phrase (the bars of one phrase on one track) — and asks for N alternatives (1 to 8). Each alternative arrives as a candidate on its own draft branch, made from a different seed. The song's main version does not change. Each candidate lists which metrics changed against the song and by how much. Rejecting a candidate removes it from the list and leaves the song exactly as it was.

**Why this priority**: AC-1; the core of "create a candidate" for a musician.

**Independent Test**: On a fixture song, request 3 alternatives for (a) track "Bass" with an alternate engine, (b) bars 5-8 of "Keys" and "Bass", (c) the second phrase of "Lead". For each candidate, every note outside its scope is byte-identical to the song; the candidate carries a metric-change list; the main version's bytes are unchanged; rejecting each candidate leaves main unchanged and the candidate no longer listed as pending.

**Acceptance Scenarios**:

1. **Given** a track scope and an alternate engine, **When** N = 3 is requested, **Then** 3 candidates are created, each on its own draft branch, each differing only on that track.
2. **Given** a region scope, **When** alternatives are created, **Then** notes before, after and on other tracks are byte-identical.
3. **Given** a phrase scope, **When** alternatives are created, **Then** only the phrase's bars on that track differ.
4. **Given** any candidate, **When** it is rejected, **Then** the main version is byte-identical to before the request.
5. **Given** N = 9, **When** requested, **Then** it is refused (at most 8), and nothing is created.

---

### User Story 2 - Restyle a song, keeping the melody (Priority: P2)

The musician asks to restyle the song into another feel or genre. The result is one candidate in which the melody notes and the section form (section labels, starts and lengths) are byte-identical to the song, and only feel, genre or texture tracks (drums, bass, chords, pads, arpeggios and similar accompaniment) are regenerated.

**Why this priority**: AC-2.

**Independent Test**: Restyle a fixture song with a lead melody and four accompaniment tracks to another style. The candidate's melody track notes and its sections are byte-identical; at least one accompaniment track differs; the main version is unchanged.

**Acceptance Scenarios**:

1. **Given** a song with a melody track, **When** it is restyled, **Then** the melody notes and sections are byte-identical in the candidate.
2. **Given** a song with no track marked as melody, **When** a restyle is requested, **Then** it is refused with a reason (the melody to keep is unknown), and nothing is created.
3. **Given** a locked accompaniment track, **When** restyled, **Then** that track is kept unchanged and listed as skipped (locked).

### Edge Cases

- A scope that contains a locked note or a locked track is refused before anything is generated (the existing lock refusal); nothing is created.
- A phrase selection that crosses a section boundary is refused; nothing is created.
- Two alternatives that come out identical are both kept, and the second is marked as a duplicate of the first.
- An alternate engine that is not available for the track's role is refused with the list of available engines.
- A stored song from before this feature opens and plays unchanged; nothing is stored until the musician asks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chooser MUST offer three scope kinds: one track with an alternate engine, a region (bars and tracks), and a phrase (bars of one phrase on one track).
- **FR-002**: A request MUST name N alternatives, 1 ≤ N ≤ 8; any other N MUST be refused with nothing created.
- **FR-003**: Each alternative MUST be a candidate on its own draft branch from the song's current main version, made with a distinct, recorded seed; the main version MUST NOT change.
- **FR-004**: In every candidate, every note outside the scope MUST be byte-identical to the base version.
- **FR-005**: Each candidate MUST list its metric changes against the base: each metric already reported for songs, its value before and after; no new metric is added and nothing the CHART reads is changed.
- **FR-006**: Rejecting a candidate MUST leave the main version byte-identical and mark the candidate rejected.
- **FR-007**: Restyle MUST create one candidate in which the melody track's notes and the section list are byte-identical to the base, and only accompaniment tracks are regenerated in the requested style.
- **FR-008**: A restyle of a song with no melody track MUST be refused with a reason.
- **FR-009**: Locked notes and tracks MUST be refused (scoped alternatives) or kept and listed as skipped (restyle).
- **FR-010**: Only offline engines are used; tests make no provider call and no spend.
- **FR-011**: Stored songs and projects MUST replay unchanged; a candidate's missing stored field takes the old route.

### Key Entities

- **Scope**: kind (track | region | phrase), track(s), bars, alternate engine (track scope).
- **Alternative set**: request (scope, N, seeds), candidates (draft branch, seed, metric changes, duplicate-of).
- **Restyle request**: target style, melody track, regenerated tracks, skipped tracks with reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixture scope kind, 100% of notes outside the scope are byte-identical in every candidate.
- **SC-002**: The main version is byte-identical after any number of requests and rejections.
- **SC-003**: The restyle candidate's melody notes and sections are byte-identical, and at least one accompaniment track differs.
- **SC-004**: Each test fails on its planted fault: regeneration writes one note outside the scope, or rejecting writes main (scoped_regeneration); restyle regenerates the melody (restyle_keeps_melody).

## Assumptions

- "Melody track" is the track whose role is lead; if several, the first in track order. Accompaniment is every other non-locked track.
- Styles are the existing offline generator styles; feel means groove and swing settings already offered by the engines.
- The chooser screen itself is a split for the studio window slot; this id covers the Qt-free service and its CLI/MCP-visible results.

## Notes

- Estimated about 5 hours: over the 3-hour line. Proposed split: MG-1451 keeps AC-1 (scoped alternatives); AC-2 (restyle keeping melody) becomes MG-1451 part B. The studio chooser panel is a further split for the studio window slot. Both Qt-free parts are planned here so one agent can take either.
