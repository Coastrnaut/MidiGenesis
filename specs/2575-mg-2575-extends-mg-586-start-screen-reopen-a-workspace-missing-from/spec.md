# Feature Specification: Reopen a song that is no longer in the recent list (MG-2575, extends MG-586)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2575 (rule-8 addition to the passed MG-586 start screen; source R8-302, unit P-E-0138). AC-1: reopen a workspace no longer in the recent list @ start-screen, test backlog.r8_302.ac01, fails on a planted copy where MG-586 behaviour is reverted. AC-2: reach a playable edit through the normal entry with zero sends; a generic offline fallback notice is not enough. AC-3: the choice ordering and recommendation assertion must also observe the fallback announcement. AC-4: the guided tour belongs to MG-603. Start: owner-start.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Does the new choice change MG-586's list of three start choices? → A: No. The three MG-586 choices stay exactly as they are (the passed test checks there are three); "Open another song…" is a separate fourth entry shown after them, with mnemonic N, never recommended (FR-001, FR-005).
- Q: What words name a refused path? → A: "No song was found at <path>." for a missing path and "<path> is not a MidiGenesis song (no song workspace or project file)." for anything else; nothing opens and the recent list is unchanged (FR-002).
- Q: What counts as a send for AC-2? → A: Any outbound request record of the opened song: request journal rows and provider audit rows; both counts must be 0 after the open (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Open a song the recent list has forgotten (Priority: P1)

The recent list keeps 8 songs. The musician wants a ninth, older song. From the start screen they choose "Open another song…",
pick its folder (or project file) and it opens. It then appears at the top of the recent list. A path that is not a song is
named as such and nothing opens.

**Why this priority**: AC-1; the start screen must not trap the person in the last 8 songs.

**Independent Test**: With 8 other songs in the recent list, a song folder that is not in it is classified as a song workspace,
opened, and afterwards is first in the list (the oldest entry drops off). An empty folder, a missing path and a text file are each
named ("not a song", "not found") and change nothing. A planted copy that only offers the recent list (MG-586 as passed) cannot
reach the song.

**Acceptance Scenarios**:

1. **Given** a song not in the recent list, **When** the musician opens it through "Open another song…", **Then** it opens and becomes the first recent song.
2. **Given** a path that is not a song, **When** it is chosen, **Then** the start screen says why in words and the recent list is unchanged.

---

### User Story 2 - Reach a playable song without any send (Priority: P1)

Opening that song through the normal entry leads to a song that can be played and edited, and nothing is sent to any provider.

**Why this priority**: AC-2.

**Independent Test**: After the open, the song has at least one track with notes, and the song's record of outbound requests is
empty (0 requests, 0 provider audit rows); the person's actions to get there are counted and are at most 3 after the path is chosen.

---

### User Story 3 - The choices and the connection words agree (Priority: P2)

The start screen shows its choices in a fixed order with "Compose with AI" recommended; when the AI is unavailable (fallback),
the connection line carries the latest fallback announcement in words, so the recommendation never hides that the AI is
offline.

**Why this priority**: AC-3.

**Independent Test**: The choice order is compose_ai, compose_offline, open_recent, open_other; only the first is recommended;
with the fallback mode and an announcement, the connection text contains that announcement word for word.

### Edge Cases

- The chosen song is already in the recent list: it moves to the top, no duplicate (MG-586 rule).
- A song locked by another MidiGenesis session: the existing lock message (MG-325, tested there) is shown by the studio window (split MG-2575-gui); the recent list is unchanged.
- A legacy project file (.mgproj): it is recognised as a project file (SC-001), opens through the existing legacy path and is added to the recent list.
- The guided tour is out of scope (MG-603).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The start screen MUST offer a fourth choice, "Open another song…", after "Open recent", that opens a chosen song folder or project file.
- **FR-002** (AC-1): A chosen path MUST be classified as song workspace, project file, not found or not a song before anything opens; only the first two open, and the other two are named in words.
- **FR-003** (AC-1): A song opened this way MUST become the first entry of the recent list under the existing MG-586 rules (cap 8, no duplicates).
- **FR-004** (AC-2): Opening it MUST send nothing: the song's outbound request records MUST stay empty, and the song MUST be playable (at least one track with notes) and editable.
- **FR-005** (AC-3): The choice order and the single recommendation MUST be checked together with the connection words in fallback mode, which MUST contain the latest announcement.
- **FR-006**: The planted copy, a chooser built only from MG-586's three choices, MUST fail the AC-1 test because no choice can reach a song outside the recent list.
- **FR-007**: The dialog button and file picker are delivered by the split MG-2575-gui.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 song folder not in a full recent list is recognised as a song and is first in the list afterwards (the oldest entry dropped); 1 of 1 project file is recognised; 3 of 3 non-song paths are refused with their words and leave the list unchanged (test `backlog.r8_302.ac01_reopen_not_recent`).
- **SC-002**: The song opened through the normal entry has at least 1 track with notes and 0 outbound requests (test `backlog.r8_302.ac02_playable_zero_sends`).
- **SC-003**: Order, recommendation and fallback words hold in 1 of 1 fallback case and 1 of 1 connected case (test `backlog.r8_302.ac03_order_and_fallback_words`).

## Assumptions

- The ledger marks MG-2575 "Start: owner-start": the spec is written ahead; implementation waits for the owner's start.
- "Playable" means the song has a track with notes the transport can play; actual audio output is not tested.
